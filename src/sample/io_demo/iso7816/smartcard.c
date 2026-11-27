/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/* Includes ------------------------------------------------------------------*/
#include <string.h>
#include "smartcard.h"
#include "smartcard_t1.h"
#include "loop_queue.h"
#include "rtl_iso7816.h"
#include "platform_utils.h"
#include "trace.h"
/* Globals ------------------------------------------------------------------*/

static ISO7816_CardInit_T ISO7816_Card_Init;
/* Static constant data for PTS request fixed Fi=512,Di=8 */
static uint8_t PTS_Request[4] = {0xFF, 0x10, 0x94, 0x7B};//PPSS,PPS0,PPS1,PCK
static uint8_t PTS_Reponse[4] = {0};// PTS response, shall be the same as PTS_Request[3].
static uint8_t PTS_Len = sizeof(PTS_Request);
uint8_t PTS_Flag = 0;

ISO7816_ATR_T ISO7816_ATR;
ISO7816_GlobalData_T ISO7816_Global_Data;

/* Functions ------------------------------------------------------------------*/
static ISO7816_ERR_E ISO7816_ATRDecode(ISO7816_ATR_T *pATR, uint8_t vLen)
{
    uint16_t byte_counter = 0; //Counter for byte which had decoded

    if (pATR == NULL)
    {
        return ERR_INVALIDPARAM;
    }

    if (((vLen + 1) < 2) || ((vLen + 1) > MAX_ATR_CHARS)) //vlen range = 1 ~ 32
    {
        return (ERR_BADATR);
    }

    /* Initialize the array of byte-exist */
    for (uint8_t i = 0; i < MAX_ATR_CHARS; i++)
    {
        pATR->byte_exist[i] = 0;
    }

    /* Copy mandatory bytes */
    pATR->decoded[POS_TS] = pATR->buffer[POS_TS];
    pATR->byte_exist[POS_TS] = 1;
    pATR->decoded[POS_T0] = pATR->buffer[POS_T0];
    pATR->byte_exist[POS_T0] = 1;
    byte_counter = POS_T0 + 1;

    /*
     Decode optional bytes according the format character.
     The present interface characters are in their specified position, and flags for them are set.
     */
    for (uint8_t i = 0; i < 4; i++)
    {
        if (pATR->byte_exist[POS_T0 + 4 * i]) //check TA1,TB1,TC1,TD1 exists
        {
            if (pATR->decoded[POS_T0 + 4 * i] & 0x10)
            {
                pATR->decoded[POS_TA1 + 4 * i] = pATR->buffer[byte_counter];
                pATR->byte_exist[POS_TA1 + 4 * i] = 1;
                byte_counter++;
            }
            if (pATR->decoded[POS_T0 + 4 * i] & 0x20)
            {
                pATR->decoded[POS_TB1 + 4 * i] = pATR->buffer[byte_counter];
                pATR->byte_exist[POS_TB1 + 4 * i] = 1;
                byte_counter++;//3
            }
            if (pATR->decoded[POS_T0 + 4 * i] & 0x40)
            {
                pATR->decoded[POS_TC1 + 4 * i] = pATR->buffer[byte_counter];
                pATR->byte_exist[POS_TC1 + 4 * i] = 1;
                byte_counter++;//4
            }
            if (pATR->decoded[POS_T0 + 4 * i] & 0x80)
            {
                pATR->decoded[POS_TD1 + 4 * i] = pATR->buffer[byte_counter];
                pATR->byte_exist[POS_TD1 + 4 * i] = 1;
                byte_counter++;
            }
        }
    }

    /* Copy historical characters*/
    for (uint8_t i = 0; i < (pATR->decoded[POS_T0] & 0x0F); i++)//i=0~10
    {
        pATR->decoded[POS_T1 + i] = pATR->buffer[byte_counter];
        pATR->byte_exist[POS_T1 + i] = 1;
        byte_counter ++;
    }

    //byte_counter must <= (vLen + 1)
    if (byte_counter > (vLen + 1))
    {
        return (ERR_BADATR);
    }

    /* Copy the check character if it exists */
    if (byte_counter < (vLen + 1))
    {
        pATR->decoded[POS_TCK] = pATR->buffer[byte_counter];
        pATR->byte_exist[POS_TCK] = 1;
    }

    return (ERR_NOERR);
}

static SC_TASK_ERR_E SC_GetSpeed(uint8_t vTA1, SC_SPEED_E *pSpeed)
{
    uint16_t speed = 372;

    switch (vTA1)
    {
    case 0x01://fi=372,fmax=4M,di=1
    case 0x11://fi=372,fmax=5M,di=1
        speed = 372 - 1;
        break;
    case 0x94://fi=512,fmax=5M,di=8
        speed = 512 / 8 - 1;
        break;
    case 0x95://fi=512,fmax=5M,di=16
        speed = 512 / 16 - 1;
        break;
    case 0x96://fi=512,fmax=5M,di=32
        speed = 512 / 32 - 1;
        break;
    default:
        return TASK_ERR_VAL_CHECK_FAIL;
    }

    *pSpeed = (SC_SPEED_E)speed;

    return TASK_ERR_NOERR;
}

/* Check if need pps. */
static bool SC_DefaultSpeedCheck(uint8_t vTA1)
{
    /* Fi = 372,Di = 1 */
    if (vTA1 == 0x01 || vTA1 == 0x11)
    {
        return true;
    }
    /*Fi = 512, Di = 8,16,32*/
    else if (vTA1 == 0x94 || vTA1 == 0x95 || vTA1 == 0x96)
    {
        return false;
    }
    else
    {
        return false;
    }
}

static void ISO7816_GlobalDataInit(void)
{
    ISO7816_Global_Data.frequence = 5000000;
    ISO7816_Global_Data.state = STATE_INITED;
    ISO7816_Global_Data.support_pwr_class = ISO7816_PWR_CLASS_B_30V;
    ISO7816_Global_Data.current_pwr_class = ISO7816_PWR_CLASS_B_30V;

    ISO7816_Global_Data.card_info.convention = ISO7816_CONVENTION_DIRECT;
    ISO7816_Global_Data.card_info.is_support_clk_stop = true;
    ISO7816_Global_Data.card_info.clk_stop_pol = ISO7816_CLK_STOP_NO_PREFER;
    ISO7816_Global_Data.card_info.power_level = ISO7816_PWR_UNKNOWN;
    ISO7816_Global_Data.card_info.speed = SC_SPEED_372;
    ISO7816_Global_Data.card_info.protocol = ISO7816_PROTOCOL_T0;

    ISO7816_Global_Data.Fi = ISO7816_ETU_DEFAULT_DIV;
    ISO7816_Global_Data.WI = ISO7816_INIT_WI;
    /* defaut wwt or cwt during ATR */
    ISO7816_Global_Data.WWT = (372 * 9600); //default 9600etu

    SC_T1_Protocol.cwi = ISO7816_INIT_CWI;
    SC_T1_Protocol.bwi = ISO7816_INIT_BWI;

    ISO7816_Card_Init.times  = 0;
    ISO7816_Card_Init.state  = INIT_STATE_COLD_RESET;
    ISO7816_Card_Init.result = ERR_NOERR;
}

/**
 * \brief       Initialize a physically connected smartcard.
 * \param[out]  pProtocol: Protocol of the physically connected smartcard.
 *              This parameter can be: 0 or 1.
 * \return      Card init status.
 */
ISO7816_ERR_E ISO7816_CardInit(uint8_t *pProtocol)
{
    uint16_t ret = 0;
    uint32_t temp = 0;

    ISO7816_GlobalDataInit();

    /* Try at least 3 times */
    while (ISO7816_Card_Init.times < MAX_INIT_TIMES)
    {
//        IO_PRINT_INFO2("ISO7816_CardInit: times %d, state %d\r\n",
//                       ISO7816_Card_Init.times, ISO7816_Card_Init.state);
        switch (ISO7816_Card_Init.state)
        {
        case INIT_STATE_COLD_RESET:
            /* Reset result & state */
            ISO7816_Card_Init.result = ERR_NOERR;
            ISO7816_Card_Init.state = INIT_STATE_RST_SET;

            /* Triger cold reset. */
            ISO7816_CardColdReset();
            break;

        case INIT_STATE_RST_SET:
            ISO7816_Card_Init.result = ERR_NOERR;
            ISO7816_Card_Init.state = INIT_STATE_ATR_WAIT;

            ISO7816_DelayCycle(400); // tb >= 400/f
            ISO7816_SetRST();
            break;

        case INIT_STATE_ATR_WAIT:
            ISO7816_Card_Init.result = ERR_NOERR;
            ISO7816_Card_Init.state = INIT_STATE_ATR_READ;

            //There will be delay between characters. If no delay is added before receiving the ATR, only one character can be received.
            platform_delay_us(20000);

            IO_PRINT_INFO1("ISO7816_CardInit: ISO7816_RX_Queue.data_size = %d", ISO7816_RX_Queue.data_size);
            if (ISO7816_RX_Queue.data_size == 0)
            {
                ISO7816_Card_Init.result = ERR_NOATR;
                ISO7816_Card_Init.state = INIT_STATE_ERROR;
            }
            ISO7816_Global_Data.state = STATE_WAIT_ATR;
            break;

        case INIT_STATE_ATR_READ:
            ISO7816_Card_Init.result = ERR_NOERR;
            ISO7816_Card_Init.state = INIT_STATE_ATR_DECODE;

            ret = loop_queue_data_out(ISO7816_ATR.buffer, &ISO7816_ATR.buffer_len);
            if (ret != true)
            {
                ISO7816_Card_Init.result = ERR_BADATR;
                ISO7816_Card_Init.state = INIT_STATE_ERROR;
            }
            break;

        case INIT_STATE_ATR_DECODE:
            ISO7816_Card_Init.result = ERR_NOERR;
            ISO7816_Card_Init.state = INIT_STATE_TS_CHECK;

            //Check ATR characters existance, buffer_len includes TS+ATR number.
            ret = ISO7816_ATRDecode(&ISO7816_ATR, (ISO7816_ATR.buffer_len - 1));

            if (ret != ERR_NOERR)
            {
                ISO7816_Card_Init.result = (ISO7816_ERR_E)ret;
                ISO7816_Card_Init.state = INIT_STATE_ERROR;
            }
            break;

        case INIT_STATE_TS_CHECK:
            ISO7816_Card_Init.result = ERR_NOERR;
            ISO7816_Card_Init.state = INIT_STATE_TA2_CHECK;

            // <ISO/IEC 7816-3:1997(E):6.4.1>
            switch (ISO7816_ATR.decoded[POS_TS])
            {
            case 0x3B:  //Direct convention
                ISO7816_ConventionConfig(0);
                ISO7816_Global_Data.card_info.convention = ISO7816_CONVENTION_DIRECT;
                break;
            case 0x3F:  //Inverse convention
                ISO7816_ConventionConfig(1);
                ISO7816_Global_Data.card_info.convention = ISO7816_CONVENTION_INVERSE;
                break;
            default:
                ISO7816_Card_Init.result = ERR_BADATR;
                ISO7816_Card_Init.state = INIT_STATE_ERROR;
                break;
            }
            break;

        case INIT_STATE_TA2_CHECK:
            ISO7816_Card_Init.result = ERR_NOERR;
            ISO7816_Card_Init.state = INIT_STATE_TCK_CHECK;

            /* Interface character TA2 is not used for protocol T=0.
               But The ME shall be able to receive interface characters
               for transmission protocols other than T=0. */
            if (ISO7816_ATR.byte_exist[POS_TA2])  // TA2 exist
            {
                /* Capable to change the mode of operation. */
                if (!(ISO7816_ATR.decoded[POS_TA2] & 0x80)) //BIT7
                {
                    /* Switch to specific mode, <7816-3:1997(E):6.6> */
                    /* Warm Reset */
                    ISO7816_CardWarmReset();
                    ISO7816_Card_Init.state = INIT_STATE_ATR_WAIT;
                    ISO7816_Card_Init.times++;
                }
                /* Unable to change the mode of operation. */
                else
                {
                    ISO7816_Card_Init.result = ERR_BADATR;
                    ISO7816_Card_Init.state = INIT_STATE_ERROR;
                }
            }
            break;

        case INIT_STATE_TCK_CHECK:
            ISO7816_Card_Init.result = ERR_NOERR;
            ISO7816_Card_Init.state = INIT_STATE_TD1_CHECK;

            if (ISO7816_ATR.byte_exist[POS_TCK])
            {
                /* The value of byte TCK shall be such that the exclusive-
                   oring of all the bytes T0 to TCK inclusive is null.
                   <7816-3:1997(E):6.4.5> */
                ISO7816_ATR.tck = ISO7816_ATR.buffer[POS_T0];
                for (uint8_t i = 2; i < (ISO7816_ATR.buffer_len - 1); i++)
                {
                    //NOTE: ReadATRNum is not including TS
                    //XOR Calculation not include TCK
                    ISO7816_ATR.tck ^= ISO7816_ATR.buffer[i];
                }
                if (ISO7816_ATR.tck != ISO7816_ATR.decoded[POS_TCK])
                {
                    ISO7816_Card_Init.result = ERR_BADATR;
                    ISO7816_Card_Init.state = INIT_STATE_ERROR;
                }
            }
            break;

        case INIT_STATE_TD1_CHECK:
            ISO7816_Card_Init.result = ERR_NOERR;
            ISO7816_Card_Init.state = INIT_STATE_TB1_CHECK;

            if (ISO7816_ATR.byte_exist[POS_TD1])
            {
                /* The "first offered protocol" should be T=0.
                   <7816-3:1997(E):6.4.3.1> */
                ISO7816_Global_Data.card_info.protocol = ISO7816_ATR.decoded[POS_TD1] & 0xF;
            }
            /* if absent TD1 ,T=0 */
            else
            {
                ISO7816_Global_Data.card_info.protocol = ISO7816_PROTOCOL_T0;
            }
            break;

        case INIT_STATE_TB1_CHECK:
            ISO7816_Card_Init.result = ERR_NOERR;
            ISO7816_Card_Init.state = INIT_STATE_TC1_CHECK;

            /* Ignore TB1 */
            if (ISO7816_ATR.byte_exist[POS_TB1] && (ISO7816_ATR.decoded[POS_TB1] != 0x00))
            {
                ISO7816_Card_Init.result = ERR_TB1;
                ISO7816_Card_Init.state = INIT_STATE_ERROR;
            }
            break;

        case INIT_STATE_TC1_CHECK:
            ISO7816_Card_Init.result = ERR_NOERR;
            ISO7816_Card_Init.state = INIT_STATE_TC2_CHECK;

            if (ISO7816_ATR.byte_exist[POS_TC1])
            {
                ISO7816_SetGT(ISO7816_ATR.decoded[POS_TC1]);//default N=0,GT=12etu
            }
            break;

        case INIT_STATE_TC2_CHECK:
            ISO7816_Card_Init.result = ERR_NOERR;
            ISO7816_Card_Init.state = INIT_STATE_TD2_CHECK;

            if (ISO7816_ATR.byte_exist[POS_TC2] && ISO7816_ATR.decoded[POS_TC2])
            {
                /* If WI == 10, reverse for feature use, <ISO/IEC 7816-3:2006 10.2 */
                ISO7816_Global_Data.WI = ISO7816_ATR.decoded[POS_TC2];
            }
            break;

        case INIT_STATE_TD2_CHECK:
            ISO7816_Card_Init.result = ERR_NOERR;
            ISO7816_Card_Init.state = INIT_STATE_TA1_CHECK;

            /* TA3 TB3 TC3 is specific for T=1 */
            if (ISO7816_ATR.byte_exist[POS_TD2])
            {
                if (ISO7816_ATR.byte_exist[POS_TD2] &&
                    ((ISO7816_ATR.decoded[POS_TD2] & 0xF) == 0x1)) //T=1
                {
                    ISO7816_Global_Data.card_info.protocol = ISO7816_PROTOCOL_T1;
                    if (ISO7816_ATR.byte_exist[POS_TA3])
                    {
                        SC_T1_Protocol.ifsc = ISO7816_ATR.decoded[POS_TA3];
                    }
                    if (ISO7816_ATR.byte_exist[POS_TB3])
                    {
                        /* first TBi(i>2) after T=1 <ISO/IEC 7816-3:2006 11.4.3 >  */
                        SC_T1_Protocol.cwi = ISO7816_ATR.decoded[POS_TB3] & 0x0F;
                        SC_T1_Protocol.bwi = (ISO7816_ATR.decoded[POS_TB3] & 0xF0) >> 4;
                    }
                    if (ISO7816_ATR.byte_exist[POS_TC3])
                    {
                        /* bit1 should be 0, EDC support LRC <ETSI TS UICC 7.2.3.1.7> */
                        if ((ISO7816_ATR.decoded[POS_TC3] & 0x01) != 0)
                        {
                            ISO7816_Card_Init.result = ERR_EDC;
                            ISO7816_Card_Init.state = INIT_STATE_ERROR;
                        }
                        if ((ISO7816_ATR.decoded[POS_TC3] & 0x01) == 1) //CRC
                        {
                            SC_T1_Protocol.rc_len = 2;
                            SC_T1_Protocol.checksum = csum_crc_compute;
                        }
                        else//LRC
                        {
                            SC_T1_Protocol.rc_len = 1;
                            SC_T1_Protocol.checksum = csum_lrc_compute;
                        }
                    }
                }
                else if ((ISO7816_ATR.byte_exist[POS_TD2] && ((ISO7816_ATR.decoded[POS_TD2] & 0xF) == 0xF)) || \
                         (ISO7816_ATR.byte_exist[POS_TD3] && ((ISO7816_ATR.decoded[POS_TD3] & 0xF) == 0xF)))//T=15
                {
                    if ((ISO7816_ATR.byte_exist[POS_TA3] && ((ISO7816_ATR.decoded[POS_TD2] & 0xF) == 0xF)) || \
                        (ISO7816_ATR.byte_exist[POS_TA4] && ((ISO7816_ATR.decoded[POS_TD3] & 0xF) == 0xF)))
                    {
                        if (ISO7816_ATR.byte_exist[POS_TA3] && ((ISO7816_ATR.decoded[POS_TD2] & 0xF) == 0xF))
                        {
                            /* Save pwr_level class */
                            ISO7816_Global_Data.card_info.clk_stop_pol = (ISO7816_CLK_STOP_POL_E)((
                                                                                                      ISO7816_ATR.decoded[POS_TA3] & 0xC0) >> 6);
                            ISO7816_Global_Data.card_info.is_support_clk_stop =
                                (ISO7816_Global_Data.card_info.clk_stop_pol == 0) ? false : true;
                            ISO7816_Global_Data.card_info.power_level = (ISO7816_PWR_LEVEL_E)(ISO7816_ATR.decoded[POS_TA3] &
                                                                                              0xF);//0x07
                        }
                        else
                        {
                            /*save pwr_level class */
                            ISO7816_Global_Data.card_info.clk_stop_pol = (ISO7816_CLK_STOP_POL_E)((
                                                                                                      ISO7816_ATR.decoded[POS_TA4] & 0xc0) >> 6);
                            ISO7816_Global_Data.card_info.is_support_clk_stop =
                                (ISO7816_Global_Data.card_info.clk_stop_pol == 0) ? false : true;
                            ISO7816_Global_Data.card_info.power_level = (ISO7816_PWR_LEVEL_E)(ISO7816_ATR.decoded[POS_TA4] &
                                                                                              0xF);
                        }

                        /* Set clock stop polar */
                        if (ISO7816_Global_Data.card_info.is_support_clk_stop && \
                            (ISO7816_Global_Data.card_info.clk_stop_pol == ISO7816_CLK_STOP_LOW))
                        {
                            ISO7816_ClockPolarConfig(0);
                        }
                        else if (ISO7816_Global_Data.card_info.is_support_clk_stop && \
                                 (ISO7816_Global_Data.card_info.clk_stop_pol == ISO7816_CLK_STOP_HIGH))
                        {
                            ISO7816_ClockPolarConfig(1);
                        }
                        else if (ISO7816_Global_Data.card_info.is_support_clk_stop) //No preference
                        {
                        }

                        /* Class selection */
                        // Not support this voltage, deactivate the card
                        if (!(ISO7816_Global_Data.card_info.power_level &
                              ISO7816_Global_Data.support_pwr_class)) //add ldo handle here
                        {
                            ISO7816_Card_Init.result = ERR_UNSUPPORT;
                            ISO7816_Card_Init.state = INIT_STATE_ERROR;
                        }
                    }
                }
                else
                {
                    ISO7816_Card_Init.result = ERR_TD2;
                    ISO7816_Card_Init.state = INIT_STATE_ERROR;
                }
            }
            break;

        case INIT_STATE_TA1_CHECK:
            ISO7816_Card_Init.result = ERR_NOERR;
            ISO7816_Card_Init.state = INIT_STATE_SUCCESS;

            /* TA2 present */
            if (ISO7816_ATR.byte_exist[POS_TA2])
            {
                ISO7816_Global_Data.card_info.protocol = ISO7816_ATR.decoded[POS_TA2] & 0xF;

                /* If TA1 is not '11', PPS procedure shall be used
                   ISO/IEC 6.3.1 TS 102 221 6.3.2 */
                if (!(ISO7816_ATR.decoded[POS_TA2] & 0x10)) //check bit5 = 0 or 1
                {
                    /* Fi,Di in TA1 shall be apply, calc following code */
                    if (ERR_NOERR != SC_GetSpeed(ISO7816_ATR.decoded[POS_TA1], &ISO7816_Global_Data.card_info.speed))
                    {
                        ISO7816_Global_Data.card_info.speed = SC_SPEED_372;
                    }
                }
                else
                {
                    /* Implicit value shall apply */
                    ISO7816_Global_Data.card_info.speed = SC_SPEED_372;
                }
            }
            /* TA2 absent */
            else
            {
                /* If FI DI is not default, pps is necessary. */
                if (ISO7816_ATR.byte_exist[POS_TA1] && (!SC_DefaultSpeedCheck(ISO7816_ATR.decoded[POS_TA1])))
                {
                    /* PPS0 */
                    PTS_Request[1] = 0x10 | (ISO7816_Global_Data.card_info.protocol);
                    /* PPS1 */
                    if (ERR_NOERR != SC_GetSpeed(ISO7816_ATR.decoded[POS_TA1], &ISO7816_Global_Data.card_info.speed))
                    {
                        PTS_Request[2] = 0x95;
                        ISO7816_Global_Data.card_info.speed = SC_SPEED_372;
                    }
                    else
                    {
                        PTS_Request[2] = ISO7816_ATR.decoded[POS_TA1];
                    }
                    /* PCK */
                    PTS_Request[3] = PTS_Request[0] ^ PTS_Request[1] ^ PTS_Request[2];

                    for (uint8_t i = 0; i < PTS_Len; i++)
                    {
                        IO_PRINT_INFO2("ISO7816_CardInit: PTS_Request[%d] = 0x%x", i, PTS_Request[i]);
                    }

                    ISO7816_SendData((uint8_t *)PTS_Request, PTS_Len);
                    PTS_Flag = 1;
                    while (PTS_Flag)
                    {
                        for (uint32_t i = 0; i < 100000; i++);
                    }

                    uint16_t data_len = 0;
                    ret = loop_queue_data_out(PTS_Reponse, &data_len);

                    if (ret != ERR_NOERR)
                    {
                        if (ret == ERR_LESSDATA)
                        {
                            if ((PTS_Reponse[0] == 0xFF) && \
                                (PTS_Reponse[1] == (PTS_Request[1] & 0xF)) && \
                                (PTS_Reponse[2] == (PTS_Reponse[1] ^ PTS_Reponse[0])))
                            {
                                ISO7816_Global_Data.card_info.speed = SC_SPEED_372;
                            }
                            else
                            {
                                ISO7816_Card_Init.result = ERR_PPS;
                                ISO7816_Card_Init.state = INIT_STATE_ERROR;
                            }
                        }
                    }
                    /* Receive PPS Response */
                    else
                    {
                        if (memcmp((const char *)PTS_Request, (const char *)PTS_Reponse, PTS_Len))
                        {
                            ISO7816_Card_Init.result = ERR_PPS;
                            ISO7816_Card_Init.state = INIT_STATE_ERROR;
                        }
                        else
                        {
                            ISO7816_Card_Init.result = ERR_NOERR;
                        }
                    }
                }
            }

            if (ERR_NOERR == ISO7816_Card_Init.result)
            {
                ISO7816_ProtocolTypeConfig(ISO7816_Global_Data.card_info.protocol);

                if (ISO7816_PROTOCOL_T1 == ISO7816_Global_Data.card_info.protocol)
                {
                    /* Init T1 protocol. */
                    SC_T1_ProtocolInit(&SC_T1_Protocol);
                    SC_T1_Protocol.ifsc = SC_DEFAULT_IFSC;
                    SC_T1_Protocol.ifsd = SC_DEFAULT_IFSD;
                }

                /* Set transmit speed */
                ISO7816_SetSpeed(ISO7816_Global_Data.card_info.speed);
                IO_PRINT_INFO2("ISO7816_CardInit: protocol %d, speed %d", ISO7816_Global_Data.card_info.protocol,
                               ISO7816_Global_Data.card_info.speed);
            }

            break;

        case INIT_STATE_SUCCESS:
            /* change wwt timer */
            {
                if (ISO7816_Global_Data.card_info.speed < SC_SPEED_372)
                {
                    ISO7816_Global_Data.Fi = 512;
                }
                else
                {
                    ISO7816_Global_Data.Fi = 372;
                }

                if (ISO7816_PROTOCOL_T0 == ISO7816_Global_Data.card_info.protocol)
                {
                    /* For T = 0, WWT = WI*960*Fi/f */
                    ISO7816_Global_Data.WWT = ISO7816_Global_Data.WI * 960 * ISO7816_Global_Data.Fi;
                    temp = ISO7816_Global_Data.WI * 960;
                }
                else if (ISO7816_PROTOCOL_T1 == ISO7816_Global_Data.card_info.protocol)
                {
                    /* For T = 1: CWT = (11 + (1<<CWI))*(Fi/Di*1/f);
                                  BWT = 11*(Fi/Di*1/f)+ (1<<BWI)*960*372/f */
                    SC_T1_Protocol.cwt = (11 + (1 << SC_T1_Protocol.cwi)) * ISO7816_Global_Data.card_info.speed;
                    SC_T1_Protocol.bwt = 11 * ISO7816_Global_Data.card_info.speed +
                                         (1 << SC_T1_Protocol.bwi) * 960 * 372;
                    temp = 11 + (1 << SC_T1_Protocol.cwi);
                }

                /* Set CWT/WWT */
                ISO7816_SetWT((uint16_t)temp);

                /* set protocol info */
                *pProtocol = ISO7816_Global_Data.card_info.protocol;
                ISO7816_Card_Init.result = ERR_NOERR;
                ISO7816_Card_Init.times = MAX_INIT_TIMES; //exit while
                ISO7816_Global_Data.state = STATE_ACTIVIED;

                IO_PRINT_INFO0("ISO7816_CardInit: INIT_STATE_SUCCESS!");
            }
            break;

        case INIT_STATE_ERROR:
            IO_PRINT_ERROR1("ISO7816_CardInit: INIT_STATE_ERROR! result = 0x%x", ISO7816_Card_Init.result);
            if (ERR_NOATR == ISO7816_Card_Init.result)
            {
                /* If the card does not provide an ATR, then the interface device
                   shall deactivate the card; After a delay of at least of 10ms,
                   the interface device shall the operating conditions of the next
                   availabel calss. <7816-3:1997(E):4.2.2> */
                ISO7816_Card_Init.times = MAX_INIT_TIMES; //exit smartcard init immediately
            }
            else if (ERR_PPS == ISO7816_Card_Init.result)
            {
                ISO7816_CardWarmReset();
                ISO7816_Card_Init.times++;
                ISO7816_Card_Init.state = INIT_STATE_ATR_WAIT;
            }
            else
            {
                //continue trying until 3 times
                ISO7816_CardDeactive();
                ISO7816_Card_Init.times++;
                ISO7816_Card_Init.state = INIT_STATE_COLD_RESET;
            }
            break;

        default:
            ISO7816_Card_Init.result = ERR_INVALIDPARAM;
            ISO7816_Card_Init.state = INIT_STATE_ERROR;
            break;
        }
    }

    return (ISO7816_Card_Init.result);
}

