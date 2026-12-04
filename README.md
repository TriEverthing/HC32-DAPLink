# HC32-DAPLink

&emsp;&emsp;本项目基于官方DAPLink，将DAPLink移植到了HC32F460的芯片上。DAPLink项目本身就有自带了一个USB协议栈，为了减少工作量没有选择第三方USB协议栈，直接使用原生USB协议栈。HC32F460的USB IP是DWC2，项目可以为其他需要移植到DWC2的开发者提供参考。

![PCB 3d图](./Images/DAPLink-STM32F103CB-1v0.png)

# 项目结构

&emsp;&emsp;项目结构如下:

```
HC32-DAPLink/
├── Software/
│   └── EmbedSoftware/
│       └── DAPLink/        # ARMmbed_DAPLink源码
│       └── DAPLink-HC32/   # HC32F460移植源文件，EIDE项目
├── Hardware/
│   ├── Boardview/          # Boardview文件
│   └── Production/         # 制造输出文件
│   └── Schmeatic/          # 原理图文件
├── Images/
├── .gitmodules
└── README.md
```

# 硬件介绍

&emsp;&emsp;硬件设计上兼容了STM32F103CB和HC32F460JETA两款芯片，HC32F460JETA的性能要比F103强上不少，但是需要移植，这是本项目的重点。

&emsp;&emsp;需要注意的是STM32F103CB和HC32F460JETA电路设计并不完全相同，选中不配置BOM上件是不一样的。

&emsp;&emsp;下表给出两者配置上件情况

| 序号 | 位号 | STM32版器件 | HC32版器件 | 封装 | 备注 |
|:--:|:--|:--|:--|:--|:--|
| 1  | U1  | STM32F103CBTx | HC32F460JETA | LQFP-48 | 主控 |
| 2  | Q1  | MMBT3906   | NC | SOT-23 | |
| 3  | R6  | 1.5kohm,5% | NC | 0402   | |
| 4  | R7  | 10kohm,5%  | NC | 0402   | |
| 5  | R6  | 1.5kohm,5% | NC | 0402   | |
| 6  | R7  | 10kohm,5%  | NC | 0402   | |
| 7  | R14 | 22ohm,5%   | NC | 0402   | |
| 8  | R9  | 10kohm,5%  | NC | 0402   | BOOT0 |
| 10 | R22 | NC | 10kohm,5%  | 0402   | BOOT0 |
| 11 | R23 | NC | 68kohm,5%  | 0402   | |
| 12 | R8  | NC | 33kohm,5%  | 0402   | |
| 13 | R23 | NC | 68kohm,5%  | 0402   | |
| 14 | R8  | NC | 33kohm,5%  | 0402   | |
| 15 | R22 | NC | 22ohm,5%   | 0402   | |

# 固件编译

&emsp;&emsp;DAPLink-HC32目录下有一个EIDE项目，在VsCode中配置好EIDE插件打开就能编译。bootloader和interface通过Switch Target选择，在EIDE选择不同的target就能生成不同的固件。

![EIDE Switch Target](./Images/eide-switchtarget-daplink.png)

&emsp;&emsp;**关于交叉编译器，选中的版本不对可能导致链接失败**。我暂时没有找到原因，因为连接器吐出log信息很少，只有一个错误。我使用xpack-arm-none-eabi-gcc-15.2.1-1.1链接失败，更换为xpack-arm-none-eabi-gcc-10.3.1-2.3成功。

&emsp;&emsp;如果没有EDIE环境，还可以使用DAPLink开发文档提供的方法。我验证了生成gun gcc的项目。此方法需要修改DAPLink源码的两处：

&emsp;&emsp;修改DAPLink/projects.yaml文件，增加下面的内容。hc32f460xe_bl是bootloader工程，hc32f460xe_if是interface工程，也就是DAPLink的应用程序。

&emsp;&emsp;python脚本会使用porgen模块产生工程，porgen模块需要根据yaml文件知道工程结构。

``` yaml
hc32f460xe_bl:
    - *module_bl
    - ../DAPLink-HC32/records/hic_hal/hc32f460xe.yaml
    - ../DAPLink-HC32/records/board/hc32f460xe_bl.yaml

hc32f460xe_if:
    - *module_if
    - records/rtos/rtos-cm4.yaml
    - records/usb/usb-hid.yaml
    - ../DAPLink-HC32/records/hic_hal/hc32f460xe.yaml
    - ../DAPLink-HC32/records/board/hc32f460je.yaml
```

&emsp;&emsp;修改DAPLink/source/hic_hal/device.h文件：

``` C
#if defined (INTERFACE_K20D5) \
    || defined (INTERFACE_K26F) \
    || defined (INTERFACE_KL26Z) \
    || defined (INTERFACE_KL27Z) \
    || defined (INTERFACE_LPC55XX)
#include "fsl_device_registers.h"
#elif defined (INTERFACE_LPC11U35)
#include "LPC11Uxx.h"
#elif defined (INTERFACE_LPC4322)
#include "LPC43xx.h"
#elif defined (INTERFACE_MAX32620)
#include "max32620.h"
#elif defined (INTERFACE_MAX32625)
#include "max32625.h"
#elif defined (INTERFACE_SAM3U2C)
#include "sam3u2c.h"
#elif defined (INTERFACE_STM32F103XB)
#include "stm32f1xx.h"
#elif defined (INTERFACE_M48SSIDAE)
#include "M480.h"
#elif defined (INTERFACE_NRF52820)
#include "nrf52820.h"
#elif defined (INTERFACE_HC32F460XE)
#include "hc32f4xx.h"
#else
#error "CMSIS core headers needed"
#endif
```

&emsp;&emsp;修改完成只需要根据DAPLink的DEVELOPERS-GUIDE.md文档产生编译工程。