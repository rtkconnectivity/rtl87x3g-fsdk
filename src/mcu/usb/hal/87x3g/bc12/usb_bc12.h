
#ifndef __USB_BC12_H
#define __USB_BC12_H

enum DETECTION_TYPE {DONOT_DETECT = 0, DO_HW_DETECT, DO_FW_DETECT, DO_USER_DEFINED};

void usb_poweron_bc12(void);
void usb_poweroff_bc12(void);
uint8_t usb_bc12_det(uint8_t detection_policy);
#define BC12_DCD_DELAY 16
#define BC12_DCD_DEBOUNCE_TIME 10
#define BC12_DCD_B_TIMEOUT 500
#define BC12_PRI_DET_DELAY 40
#define BC12_NON_STD_DELAY 10
#define BC12_WAIT_DELAY 20
#define BC12_SECOND_DET_DELAY 40
void api_usb_output_vdm_src(void);
void api_usb_output_vdp_src(void);
void api_usb_output_rdm_dwn(void);
void api_usb_output_idm_snk(void);
void api_usb_output_idp_src(void);
void api_usb_output_idp_snk(void);
void bc12_close_vbus_det(void);

#endif


