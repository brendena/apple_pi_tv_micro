# install
* west init -m https://github.com/brendena/apple_pi_tv_micro.git --mr main apple_pi_tv 

# build
* west build -b rpi_pico2/rp2350a/m33 app
* west build -b rpi_pico app 

# REF
* zephyr/drivers/i2c/target