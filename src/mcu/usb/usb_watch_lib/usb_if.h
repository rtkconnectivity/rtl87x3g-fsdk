#ifndef USB_IF_H
#define USB_IF_H

#include <stdint.h>

typedef struct
{
    int (*app_usb_read_sd)(uint32_t sector, uint32_t buf, uint16_t blk_size, uint16_t blk_num);
    int (*app_usb_write_sd)(uint32_t sector, uint32_t buf, uint16_t blk_size, uint16_t blk_num);
    uint32_t (*usb_get_sd_block_num)(void);
} T_MSC_SD_CB;

typedef enum
{
    USB_VENDOR_ID = 0,
    USB_PRODUCT_ID = 1,
} T_USB_ID_TYPE;

typedef enum
{
    USB_MANUFACTURE_STRING = 1,
    USB_PRODUCT_STRING = 2,
    USB_SERIAL_NUMBER = 3,
} T_USB_STRING_TYPE;

typedef enum
{
    USB_CHARGE_ONLY_PORT,
    USB_CHARGE_DATA_PORT,
    USB_UNKNOWN_PORT,
} T_USB_PORT_TYPE;

void usb_if_register_sd_cb(const T_MSC_SD_CB *sd_cb);

/**
 * @brief Invoke this API if you want to set your own vendor id and product id in device descriptor.
 */
void usb_set_id_in_descriptor(T_USB_ID_TYPE type, uint16_t id);

/**
 * @brief Invoke this API if you want to set your own string descriptor.
 *
 * @param[in] p_string A unicode string. The number of characters in the string shall be no more than 32.
 * @param[in] len Length of the string in byte include terminator L'\0'.
 */
void usb_set_string_in_descriptor(T_USB_STRING_TYPE type, const uint16_t *p_string, uint8_t len);

/**
 * @brief Detect what kind of USB port is connected. This API can be invoked after ADP_IN intrrupt is detected.
 */
T_USB_PORT_TYPE usb_detect_port_type(void);

/**
 * @brief Try to start USB function.
 *
 * @return Operation result.
 * @retval 0 USB start success.
 * @retval 1 USB has already started.
 * @retval -1 Charge-only cable is inserted. USB will not start.
 * @retval Others USB start failed.
 */
int usb_if_start(void);  // Start using last mode. Default mode is read/write.
int usb_if_start_read_only(void);
int usb_if_start_read_write(void);

/**
 * @brief Try to stop usb function.
 *
 * @return Operation result.
 * @retval 0 USB stop success.
 * @retval 1 USB has already stopped.
 */
int usb_if_stop(void);


#define USE_LIB_V3  0

#endif  // USB_IF_H

