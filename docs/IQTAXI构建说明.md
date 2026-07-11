# IQTAXI构建说明

## 1.快速开始

在github的仓库当中，存放着IQTAXI相关的源码构建工程，对于其中上位机相关的驱动在host_app当中，FPGA工程在hdl目录下，下位机程序一半在board下。每个设备一般都会对应自己的一个专属的文件夹。本文档以E200和E206为例，介绍这两个设备是如何与IQTAXI配合起来使用的。

```bash
wcc@wcc-B760:~/vm_box/xilinx_image_builder$ tree -L 1
.
├── arm-trusted-firmware
├── board
├── build
├── buildroot-external
├── buildroot-xilinx
├── device-tree-xlnx
├── docs
├── embeddedsw
├── factory-auth
├── hdl
├── host_app
├── iq_capture_system.md
├── linux-xlnx
├── Makefile
├── README.md
├── scripts
├── templates
├── u-boot-xlnx
└── versions.mk
```

### 1.1 设备启动

将SD卡启动镜像解压缩之后，拷贝到SD卡当中，将E200的启动模式调整为SD卡启动。当前镜像启动之后会自动运行下位机程序，无需手动运行。默认情况下，E200的以太网IP地址默认为192.168.1.10。

系统启动完成，并且下位机程序执行完成之后，系统的状态等会按照心跳灯的方式进行闪烁。然后我们就可以配合上位机来使用这个设备了。



### 1.2 上位机驱动安装

E200和E206的上位机驱动程序在 `host_app/e200/MICROPHASE_IQ_TAXI` 路径下:

```bash
cd host_app/e200/MICROPHASE_IQ_TAXI
mkdir build && cd build
cmake ../
make -j12
sudo make install 
sudo ldconfig
```

上面的步骤会按照IQTAXI的驱动，基于IQTAXI的GNU Radio插件，基于IQTAXI的UHD插件，基于IQTAXI的SoapySDR插件等。除了这些常用的软件，上位机还会编译出一些用于测试SDR设备的单独的功能的上位机程序，和一些简单的GUI应用程序。

### 1.3 测试SDR的一些基本功能

当前SDR的功能相对来说是比较完备的

#### 1.3.1 通过SDR接收信号

```bash
wcc@wcc-B760:~/vm_box/xilinx_image_builder/host_app/e200/MICROPHASE_IQ_TAXI/build$ ./src/example/e200_iq_example   --addr 192.168.1.10   --mode rx   --duration 10   --sample-rate 20000000   --rx-lo 2400000000   --rx-gain 20   --rx-request 4096
E200 IQ example
  addr          : 192.168.1.10
  mode          : rx
  duration      : 10 s
  sample rate   : 20000000
  rx lo         : 2400000000
  tx lo         : 2400000000
  rx gain       : 20
  tx atten      : 10
  rx request    : 4096
  tx packet     : 1024
  tx tone       : 1e+06
  tx amplitude  : 0.1

2026-07-07 17:21:42.993 [INFO] Create udp addr 192.168.1.10 port 49208
2026-07-07 17:21:42.994 [INFO] Create udp addr 192.168.1.10 port 49200
2026-07-07 17:21:42.996 [INFO] Create udp addr 192.168.1.10 port 49202
2026-07-07 17:21:42.997 [INFO] Create udp addr 192.168.1.10 port 49209
RX stats
  elapsed        : 9.999 s
  reads          : 48822
  samples        : 199974912
  effective rate : 19999864 Sa/s
  short reads    : 0
  zero reads     : 0
  recv errors    : 0
  timestamp gaps : 0
  first timestamp: 338100739094
  last timestamp : 338300709910
  avg IQ power   : 48.25
  peak abs       : 248
  wire packets   : 585870
  wire samples   : 199977096
  wire seq errors: 0
  host drops     : 0
```



#### 1.3.2 通过SDR同时收发信号

```bash
wcc@wcc-B760:~/vm_box/xilinx_image_builder/host_app/e200/MICROPHASE_IQ_TAXI/build$ ./src/example/e200_iq_example \
  --addr 192.168.1.10 \
  --mode duplex \
  --duration 10 \
  --sample-rate 20000000 \
  --rx-lo 2400000000 \
  --tx-lo 2400000000 \
  --rx-gain 20 \
  --tx-atten 10 \
  --tx-tone 1000000 \
  --tx-amp 0.10
E200 IQ example
  addr          : 192.168.1.10
  mode          : duplex
  duration      : 10 s
  sample rate   : 20000000
  rx lo         : 2400000000
  tx lo         : 2400000000
  rx gain       : 20
  tx atten      : 10
  rx request    : 4096
  tx packet     : 1024
  tx tone       : 1e+06
  tx amplitude  : 0.1

2026-07-07 17:23:24.689 [INFO] Create udp addr 192.168.1.10 port 49208
2026-07-07 17:23:24.689 [INFO] Create udp addr 192.168.1.10 port 49200
2026-07-07 17:23:24.691 [INFO] Create udp addr 192.168.1.10 port 49202
2026-07-07 17:23:24.692 [INFO] Create udp addr 192.168.1.10 port 49209
RX stats
  elapsed        : 9.999 s
  reads          : 48823
  samples        : 199979008
  effective rate : 19999635 Sa/s
  short reads    : 0
  zero reads     : 0
  recv errors    : 0
  timestamp gaps : 0
  first timestamp: 340134508498
  last timestamp : 340334483410
  avg IQ power   : 89.19
  peak abs       : 291
  wire packets   : 585882
  wire samples   : 199981192
  wire seq errors: 0
  host drops     : 0

TX stats
  elapsed          : 10.014 s
  iterations       : 195916
  requested samples: 200617984
  sent samples     : 200617984
  enqueue rate     : 20033675 Sa/s
  short writes     : 0
  zero writes      : 0
  fc ready         : yes
  fc pauses        : 212
  fc wait timeouts : 0

result: PASS
```



#### 1.3.3 使用GNU Radio进行数据收发

可以使用 GNU Radio搭建一个简单的数据收发模块

**![image-20260707172451930](./IQTAXI构建说明.assets/image-20260707172451930.png)**

****

![image-20260707172619603](./IQTAXI构建说明.assets/image-20260707172619603.png)

#### 1.3.4 使用UHD插件接入到GQRX当中

![image-20260707172722382](./IQTAXI构建说明.assets/image-20260707172722382.png)

![image-20260707172746530](./IQTAXI构建说明.assets/image-20260707172746530.png)

#### 1.3.5 使用上位机进行SD/Flash 固件更新，以太网IP，MAC持久化设置

在提供的例子当中，有一个GUI程序，该程序可以针对E200，E206提供固件更新，以太网设置持久化的配置。

```bash
./src/example/iqtaxi_firmware_update_gui
```

对于E200设备，为了兼容原始的PlutoSDR固件，所以FLash不能进行操作，只能进行SD卡的更新。在下方有一些列的可以供操作的选项。

![image-20260707172943081](./IQTAXI构建说明.assets/image-20260707172943081.png)

其中在更新完SD卡镜像或者执行以太网先关的修改之后，都需要我们自己手动重启设备，这些修改才会真正生效。



## 2. 系统构建原理

### 2.1 FPGA部分

