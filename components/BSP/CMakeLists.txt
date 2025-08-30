set(src_dirs
            KEY
            IIC
            LCD
            LED
            SDIO
            SPI
            XL9555
			TOUCH
            I2S)

set(include_dirs
            KEY
            IIC
            LCD
            LED
            SDIO
            SPI
			TOUCH
            XL9555
            I2S)

set(requires
            driver
            esp_lcd
            esp_common
            log
            fatfs)

idf_component_register(SRC_DIRS ${src_dirs} INCLUDE_DIRS ${include_dirs} REQUIRES ${requires})

component_compile_options(-ffast-math -O3 -Wno-error=format=-Wno-format)