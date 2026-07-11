# I2C HID driver



### example DTS

```dts

/*
trigger line == active low
Make sure you set that in your overlay
*/

&i2c1 {
    status = "okay";
	clock-frequency = <I2C_BITRATE_STANDARD>;
    i2c_hid: i2c-hid@21 {
        status = "okay";
        compatible = "zephyr,i2c-target-hid";
        reg = <0x21>;
        int-gpios = <&gpio0 8 GPIO_ACTIVE_LOW>;
    };
};
```
