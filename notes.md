## sending files
* scp ./build/zephyr/zephyr.elf  pi@raspberrypi.local:~/Downloads/

## programmiong
only works with raspberry pi 4 since this is bit banged 
* sudo openocd -f interface/raspberrypi-swd.cfg -f target/rp2350.cfg -c "program zephyr.elf verify reset exit"

## enable seeing serial uart
* normally it goes out gpio 14,15
* it also attached to the BLE

so to view this you need to 
* control Centre (gui way)
    * enable serial port
    * disable serial console
* disable ble
    * /boot/firmware/config.txt
    * dtoverlay=disable-bt

Then you should see it in /dev/serial0
