################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Lab/f22.c \
../Core/Lab/f22_ui.c \
../Core/Lab/lab_f22.c \
../Core/Lab/lab_port.c 

OBJS += \
./Core/Lab/f22.o \
./Core/Lab/f22_ui.o \
./Core/Lab/lab_f22.o \
./Core/Lab/lab_port.o 

C_DEPS += \
./Core/Lab/f22.d \
./Core/Lab/f22_ui.d \
./Core/Lab/lab_f22.d \
./Core/Lab/lab_port.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Lab/%.o Core/Lab/%.su Core/Lab/%.cyclo: ../Core/Lab/%.c Core/Lab/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DLAB_VTOUCH -DLV_CONF_INCLUDE_SIMPLE -DUSE_STM32F429I_DISCOVERY_REVD -DSTM32F429xx -c -I../Core/Inc -I../Core/Lab -I../Drivers/BSP/STM32F429I-Discovery -I../Middlewares/Third_Party/lvgl -I../USB_HOST/App -I../USB_HOST/Target -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I../Middlewares/ST/STM32_USB_Host_Library/Core/Inc -I../Middlewares/ST/STM32_USB_Host_Library/Class/CDC/Inc -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Lab

clean-Core-2f-Lab:
	-$(RM) ./Core/Lab/f22.cyclo ./Core/Lab/f22.d ./Core/Lab/f22.o ./Core/Lab/f22.su ./Core/Lab/f22_ui.cyclo ./Core/Lab/f22_ui.d ./Core/Lab/f22_ui.o ./Core/Lab/f22_ui.su ./Core/Lab/lab_f22.cyclo ./Core/Lab/lab_f22.d ./Core/Lab/lab_f22.o ./Core/Lab/lab_f22.su ./Core/Lab/lab_port.cyclo ./Core/Lab/lab_port.d ./Core/Lab/lab_port.o ./Core/Lab/lab_port.su

.PHONY: clean-Core-2f-Lab

