################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar.c \
../Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_chinese.c \
../Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_header_arrow.c \
../Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_header_dropdown.c 

OBJS += \
./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar.o \
./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_chinese.o \
./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_header_arrow.o \
./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_header_dropdown.o 

C_DEPS += \
./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar.d \
./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_chinese.d \
./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_header_arrow.d \
./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_header_dropdown.d 


# Each subdirectory must supply rules for building sources it contributes
Middlewares/Third_Party/lvgl/src/widgets/calendar/%.o Middlewares/Third_Party/lvgl/src/widgets/calendar/%.su Middlewares/Third_Party/lvgl/src/widgets/calendar/%.cyclo: ../Middlewares/Third_Party/lvgl/src/widgets/calendar/%.c Middlewares/Third_Party/lvgl/src/widgets/calendar/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DLAB_VTOUCH -DLV_CONF_INCLUDE_SIMPLE -DUSE_STM32F429I_DISCOVERY_REVD -DSTM32F429xx -c -I../Core/Inc -I../Core/Lab -I../Drivers/BSP/STM32F429I-Discovery -I../Middlewares/Third_Party/lvgl -I../USB_HOST/App -I../USB_HOST/Target -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I../Middlewares/ST/STM32_USB_Host_Library/Core/Inc -I../Middlewares/ST/STM32_USB_Host_Library/Class/CDC/Inc -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Middlewares-2f-Third_Party-2f-lvgl-2f-src-2f-widgets-2f-calendar

clean-Middlewares-2f-Third_Party-2f-lvgl-2f-src-2f-widgets-2f-calendar:
	-$(RM) ./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar.cyclo ./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar.d ./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar.o ./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar.su ./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_chinese.cyclo ./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_chinese.d ./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_chinese.o ./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_chinese.su ./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_header_arrow.cyclo ./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_header_arrow.d ./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_header_arrow.o ./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_header_arrow.su ./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_header_dropdown.cyclo ./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_header_dropdown.d ./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_header_dropdown.o ./Middlewares/Third_Party/lvgl/src/widgets/calendar/lv_calendar_header_dropdown.su

.PHONY: clean-Middlewares-2f-Third_Party-2f-lvgl-2f-src-2f-widgets-2f-calendar

