/*******************************************************************************
* File Name        : gpu_enabled_app.c
*
* Description      : The file contains functions that perform graphics display
*                    related tasks like initializing graphics stack and vglite,
*                    drawing the image via its vector data paths.
*
* Related Document : See README.md
*
********************************************************************************
* Copyright 2025, Cypress Semiconductor Corporation (an Infineon company) or
* an affiliate of Cypress Semiconductor Corporation.  All rights reserved.
*
* This software, including source code, documentation and related
* materials ("Software") is owned by Cypress Semiconductor Corporation
* or one of its affiliates ("Cypress") and is protected by and subject to
* worldwide patent protection (United States and foreign),
* United States copyright laws and international treaty provisions.
* Therefore, you may use this Software only as provided in the license
* agreement accompanying the software package from which you
* obtained this Software ("EULA").
* If no EULA applies, Cypress hereby grants you a personal, non-exclusive,
* non-transferable license to copy, modify, and compile the Software
* source code solely for use in connection with Cypress's
* integrated circuit products.  Any reproduction, modification, translation,
* compilation, or representation of this Software except as specified
* above is prohibited without the express written permission of Cypress.
*
* Disclaimer: THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND,
* EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, NONINFRINGEMENT, IMPLIED
* WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE. Cypress
* reserves the right to make changes to the Software without notice. Cypress
* does not assume any liability arising out of the application or use of the
* Software or any product or circuit described in the Software. Cypress does
* not authorize its products for use in any products where a malfunction or
* failure of the Cypress product may reasonably be expected to result in
* significant property damage, injury or death ("High Risk Product"). By
* including Cypress's product in a High Risk Product, the manufacturer
* of such system or application assumes all risk of such use and in doing
* so agrees to indemnify Cypress against all liability.
*******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "gpu_enabled_app.h"
#include "infineon_logo_paths.h"
#include "retarget_io_init.h"
#include "display_config.h"

/*******************************************************************************
 * Macros
*******************************************************************************/
#define GPU_INT_PRIORITY                       (3U)
#define DEF_X_SCALE                            (0.7f)
#define DEF_Y_SCALE                            (0.7f)
#define TRANSFORMATION_OFFSET                  (2U)
#define X_TRANSLATE                            (50.0f)
#define Y_TRANSLATE                            (-150.0f)
#define DISP_CLEAR_DELAY_MS                    (50U)

#define RESET_VAL                              (0U)

/*******************************************************************************
* Global Variables
*******************************************************************************/
static GFXSS_Type* base = (GFXSS_Type*) GFXSS;
static cy_stc_gfx_context_t gfx_context;

vg_lite_buffer_t buffer;
static vg_lite_matrix_t matrix;

/* Heap memory for VGLite to allocate memory for buffers, command, and
 * tessellation buffers
 */
CY_SECTION(".cy_gpu_buf") \
uint8_t vglite_heap[VGLITE_HEAP_SIZE] = { 0xFF };

/* GPU memory configuration */
vg_module_parameters_t gpu_mem_params = 
{
    .register_mem_base      = (uint32_t) GFXSS_GFXSS_GPU_GCNANO,
    .gpu_mem_base[0]        = GPU_MEM_BASE,
    .contiguous_mem_base[0] = (volatile void *) vglite_heap,
    .contiguous_mem_size[0] = VGLITE_HEAP_SIZE
};

/* GPU IRQ configuration */
cy_stc_sysint_t gpu_irq_cfg =
{
    .intrSrc      = gfxss_interrupt_gpu_IRQn,
    .intrPriority = GPU_INT_PRIORITY
};

/*******************************************************************************
* Function Name: gpu_irq_handler
********************************************************************************
* Summary:
*  GPU interrupt handler which gets invoked when the GPU finishes composing
*  a frame.
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
static void gpu_irq_handler(void)
{
    Cy_GFXSS_Clear_GPU_Interrupt(GFXSS, &gfx_context);
    vg_lite_IRQHandler();
}


/*******************************************************************************
* Function Name: cleanup
********************************************************************************
* Summary:
*  This function clears path member values and frees the GPU memory. Ultimately
*  deallocates all resources and free up all the memory initialized by the
*  vg_lite_init function.
*
* Parameters:
*  none
*
* Return:
*  none
*
*******************************************************************************/
void cleanup(void)
{
    uint8_t i;
    for (i = 0; i < PATH_COUNT; i++)
    {
        /* Clear and reset path member values */
        vg_lite_clear_path(&path[i]);
    }

    /* Deallocate all the resource and free up all the VGLite memory */
    vg_lite_close();
}


/*******************************************************************************
* Function Name: cm55_ns_gfx_task
********************************************************************************
* Summary:
*   It initializes:
*       - 4.3-inch Raspberry Pi display" and vglite driver.
*       - Allocate vglite buffers.
*       - Load an identity matrix into a matrix variable.
*       - Translate the matrix to a new location.
*       - Scales the matrix in both horizontal and vertical directions.
*       - Draw the image using GPU and render it in
*         framebuffer.
*
* Parameters:
*  void *arg: not used
*
* Return:
*  void
*
*******************************************************************************/
void cm55_ns_gfx_task(void *arg)
{
    CY_UNUSED_PARAMETER(arg);

    cy_en_gfx_status_t status;
    vg_lite_error_t error = VG_LITE_SUCCESS;

    /* Prevent CPU to go to DeepSleep */
    mtb_hal_syspm_lock_deepsleep();

    /* Configure the 4.3-inch display panel */
    display_config();

    /* Initializes the graphics subsystem according to the configuration */
    status = Cy_GFXSS_Init(base, &GFXSS_config, &gfx_context);

    if (CY_GFX_SUCCESS == status)
    {

        if (CY_SYSINT_SUCCESS != Cy_SysInt_Init(&gpu_irq_cfg, gpu_irq_handler))
        {
            printf("[%s: %d] GPU IRQ initialization failed.\r\n", __func__, __LINE__);
            handle_app_error();
        }

        /* Enable GPU interrupt */
        Cy_GFXSS_Enable_GPU_Interrupt(base);

        /* Enable GFX GPU interrupt in NVIC. */
        NVIC_EnableIRQ(GFXSS_GPU_IRQ);

        /* Allocate memory for VGLite from the vglite_heap_base */
        vg_lite_init_mem(&gpu_mem_params);

        /* Initialize vglite context */
        error = vg_lite_init(DISP_W, DISP_H);
        if (VG_LITE_SUCCESS == error)
        {
            /* Allocate the off-screen buffer0 */
            buffer.width  = DISP_W;
            buffer.height = DISP_H;
            buffer.format = VG_LITE_BGR565;

            error = vg_lite_allocate(&buffer);
            if (error)
            {
                printf("Buffer allocation failed in vglite space, error: %d\r\n", error);
                cleanup();
                handle_app_error();
            }

            /* Clear the buffer with White */
            error = vg_lite_clear(&buffer, NULL, WHITE_COLOR);
            if (error)
            {
                printf("Clear failed: vg_lite_clear() returned error %d\r\n", error);
                cleanup();
                handle_app_error();
            }

            /* Sets Video/Graphics layer buffer address and
             * transfer the frame buffer to DC
             */
            Cy_GFXSS_Set_FrameBuffer(base, (uint32_t*) buffer.address,
                                     &gfx_context);

            Cy_SysLib_Delay(DISP_CLEAR_DELAY_MS);

            /* Loads an identity matrix */
            vg_lite_identity(&matrix);

            /* Translate the matrix to adjust image to the center of display */
            vg_lite_translate(X_TRANSLATE, Y_TRANSLATE, &matrix);

            /* Set the default scale of the matrix */
            vg_lite_scale(DEF_X_SCALE, DEF_Y_SCALE, &matrix);

            for (uint8_t count = 0; count < PATH_COUNT; count++)
            {
                /* Draw the vector path using GPU */
                error = vg_lite_draw(&buffer, &path[count], VG_LITE_FILL_EVEN_ODD,
                        &matrix, VG_LITE_BLEND_NONE, color_data[count]);

                if (error)
                {
                    printf("vg_lite_draw() returned error %d\r\n", error);
                    cleanup();
                    handle_app_error();
                }
            }

            /* Flush command buffer and wait for GPU to complete */
            vg_lite_finish();

            /* Sets Video/Graphics layer buffer address and
             * transfer the frame buffer to DC
             */
            Cy_GFXSS_Set_FrameBuffer(base, (uint32_t*)buffer.address,
                                     &gfx_context);
        }
        else
        {
            printf("vg_lite engine initialization failed, error: %d\r\n", status);
            cleanup();
            handle_app_error();
        }
    }
    else
    {
        printf("Graphics subsystem initialization failed, error: %d\r\n", status);
        handle_app_error();
    }

    for(;;)
    {
        vTaskDelay(pdMS_TO_TICKS(GFX_TASK_DELAY_MS));
    }

}


/* [] END OF FILE */