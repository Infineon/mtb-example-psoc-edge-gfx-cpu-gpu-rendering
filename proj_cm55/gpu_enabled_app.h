/*******************************************************************************
* File Name        : gpu_enabled_app.h
*
* Description      : This file includes the macros and function prototypes used
*                    in gpu_enabled_app.c
*
* Related Document : See README.md
*
********************************************************************************
* (c) 2025-2026, Infineon Technologies AG, or an affiliate of Infineon
* Technologies AG. All rights reserved.
* This software, associated documentation and materials ("Software") is
* owned by Infineon Technologies AG or one of its affiliates ("Infineon")
* and is protected by and subject to worldwide patent protection, worldwide
* copyright laws, and international treaty provisions. Therefore, you may use
* this Software only as provided in the license agreement accompanying the
* software package from which you obtained this Software. If no license
* agreement applies, then any use, reproduction, modification, translation, or
* compilation of this Software is prohibited without the express written
* permission of Infineon.
*
* Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
* IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
* INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
* THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
* SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
* Infineon reserves the right to make changes to the Software without notice.
* You are responsible for properly designing, programming, and testing the
* functionality and safety of your intended application of the Software, as
* well as complying with any legal requirements related to its use. Infineon
* does not guarantee that the Software will be free from intrusion, data theft
* or loss, or other breaches ("Security Breaches"), and Infineon shall have
* no liability arising out of any Security Breaches. Unless otherwise
* explicitly approved by Infineon, the Software may not be used in any
* application where a failure of the Product or any consequences of the use
* thereof can reasonably be expected to result in personal injury.
*******************************************************************************/

#ifndef GPU_ENABLED_APP_H_
#define GPU_ENABLED_APP_H_

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */


/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cybsp.h"
/* 4.3 inch LCD display header */
#include "mtb_disp_dsi_waveshare_4p3.h"

#include "vg_lite_platform.h"
#include "cy_retarget_io.h"

#include "cy_time.h"

#include "FreeRTOS.h"
#include "task.h"
#include "cyabs_rtos.h"
#include "cyabs_rtos_impl.h"

/*******************************************************************************
* Macros
*******************************************************************************/
#define GFX_TASK_NAME                       ("CM55 Gfx Task")
#define GFX_TASK_STACK_SIZE                 (configMINIMAL_STACK_SIZE * 8)
#define GFX_TASK_PRIORITY                   (3U)
#define GFX_TASK_DELAY_MS                   (20U)

#define WHITE_COLOR                         (0x00FFFFFFU)

/* Display controller command commit mask */
#define DISPLAY_MASK                        (0x00000001U)

#define COLOR_DEPTH                         (16U)   /* in bits */
#define BITS_PER_PIXEL                      (8U)
#define APP_BUFFER_COUNT                    (2U)
/* 64 KB */
#define DEFAULT_GPU_CMD_BUFFER_SIZE         ((64U) * (1024U))
#define DISP_H                              (MTB_DISP_WAVESHARE_4P3_VER_RES)
#define DISP_W                              (MTB_DISP_WAVESHARE_4P3_HOR_RES)
#define GPU_TESSELLATION_BUFFER_SIZE        ((DISP_H) * 128U)
#define FRAME_BUFFER_SIZE                   ((DISP_W) * (DISP_H) * \
                                            ((COLOR_DEPTH) / (BITS_PER_PIXEL)))

#define VGLITE_HEAP_SIZE                    (((FRAME_BUFFER_SIZE) * \
                                            (APP_BUFFER_COUNT)) + \
                                            ((DEFAULT_GPU_CMD_BUFFER_SIZE) * \
                                            (APP_BUFFER_COUNT)) + \
                                            ((GPU_TESSELLATION_BUFFER_SIZE) * \
                                            (APP_BUFFER_COUNT)))

#define GPU_MEM_BASE                        (0x0U)

/*******************************************************************************
* Function Prototypes
*******************************************************************************/
void cm55_ns_gfx_task(void *arg);
void cleanup(void);

#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* GPU_ENABLED_APP_H_ */
