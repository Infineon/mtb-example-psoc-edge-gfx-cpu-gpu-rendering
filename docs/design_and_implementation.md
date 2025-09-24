[Click here](../README.md) to view the README.

## Design and implementation

This project uses [4.3-inch Capacitive Touch IPS Display for Raspberry Pi, DSI Interface, 800x480 pixel](https://www.waveshare.com/4.3inch-dsi-lcd.htm) from Waveshare. The LCD houses a Chipone ICN6211 display controller and uses the MIPI DSI interface.

The design of this application is minimalistic to get started with code examples on PSOC&trade; Edge MCU devices. All PSOC&trade; Edge E84 MCU applications have a dual-CPU three-project structure to develop code for the CM33 and CM55 cores. The CM33 core has two separate projects for the secure processing environment (SPE) and non-secure processing environment (NSPE). A project folder consists of various subfolders, each denoting a specific aspect of the project. The three project folders are as follows:

**Table 1. Application projects**

Project | Description
--------|------------------------
*proj_cm33_s* | Project for CM33 secure processing environment (SPE)
*proj_cm33_ns* | Project for CM33 non-secure processing environment (NSPE)
*proj_cm55* | CM55 project

<br>

In this code example, at device reset, the secure boot process starts from the ROM boot with the secure enclave (SE) as the root of trust (RoT). From the secure enclave, the boot flow is passed on to the system CPU subsystem where the secure CM33 application starts. After all necessary secure configurations, the flow is passed on to the non-secure CM33 application. Resource initialization for this example is performed by this CM33 non-secure project. It configures the system clocks, pins, clock to peripheral connections, and other platform resources. It then enables the CM55 core using the `Cy_SysEnableCM55()` function and puts itself (CM33) into DeepSleep mode. The main firmware executes on the CM55 core.

The CM55 application drives the LCD and renders the image using PSOC&trade; Edge graphics subsystem. The graphics subsystem of PSOC&trade; Edge MCU houses an independent 2.5D graphics processing unit (GPU), a display controller (DC), and a MIPI DSI host controller with MIPI D-PHY physical layer interface.

The GPU supports vector graphics (draw circles, rectangles, quadratic curves) and font support. In this code example, two use cases are considered. The target image can be displayed with or without enabling the GPU.

When running the **GPU-disabled** app, the pixel data array (16-bit RGB565) of the image is used directly for rendering it on the display. For generating the image pixel data array, the [LVGL - Online Image Converter tool](https://lvgl.io/tools/imageconverter) by [LVGL](https://lvgl.io/) is used.

When running the **GPU-enabled** app, VGLite driver APIs are used to carry out operations such as scale and translate the vector path data. After the GPU renders the frames, they are then transferred to the MIPI DSI host controller via the DC and displayed on the LCD.

Following are the important parts in this code example:

- **proj_cm55/infineon_logo.h:** This file contains the pixel data array for the `832x480` pixel Infineon logo image displayed by GPU-disabled app

- **proj_cm55/infineon_logo_paths.h:** This file contains the vector path data for the Infineon logo. This path data is consumed by the `vg_lite_draw` API to display the image by GPU-enabled app

- **Application code:** Here, the CM55 CPU utilizes the graphics subsystem and VGLite APIs to render the target image. The `main()` function in the *proj_cm55* > *main.c* file first initializes the BSP. After that it performs the retarget-io initialization to use the debug UART port followed by initialization of the graphics subsystem and the LCD display driver

  If the **GPU-disabled** app is built and run, the app executes from `main()` function itself, the pixel data array is stored in the PSOC&trade; Edge MCU's system SRAM (SoCMEM) memory region during MCU programming and pointer to this array is passed to the graphics subsystem's driver `Cy_GFXSS_Set_FrameBuffer()` function, which instructs the display controller (DC) to render the image on the display

  If the **GPU-enabled** app is built and run the `main()` function, it creates the **cm55_ns_gfx_task** FreeRTOS task. The **cm55_ns_gfx_task** performs the LCD panel and VGLite initialization. It creates the VGLite buffer and sets up the identity matrix. Once all the initializations are completed, this task invokes `vg_lite_draw` function to draw the Infineon logo and then finally render the image on LCD using `Cy_GFXSS_Set_FrameBuffer`