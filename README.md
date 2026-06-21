# AOC Bridge

This is a tool that allow transmits audio from a audio device to a Benshi/AOC-protocol radio (UV-Pro, UV-50Pro, GA-5WB, VR-N75, VR-N76, VR-N7500, VR-N7600) over Bluetooth. This makes a bridge between the radio and software like fldigi or any other application that controls PTT, allowing you to use the radio as a regular audio interface for digital modes or voice.

## Dependencies

### Debian / Ubuntu

```
sudo apt install \
    libcli11-dev \
    libboost-dev \
    libsbc-dev \
    libserialport-dev \
    libportaudio2 \
    portaudio19-dev \
    cmake \
    build-essential
```

## Build

```
mkdir build
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
```

## Usage

```
AOC Bridge - AOC Radio audio transmiter bridge
Usage: ./aocbridge [OPTIONS]

Options:
  -h,--help                   Print this help message and exit
  -r,--rfcomm TEXT [/dev/rfcomm0] 
                              RFCOMM/BT AOC device path
  -t,--ptt-type TEXT [serial] 
                              PTT type: serial or fldigi
  -p,--ptt TEXT [/dev/ttyACM0] 
                              PTT serial device path
  --fldigi-host TEXT [127.0.0.1] 
                              fldigi XML-RPC host
  --fldigi-port UINT [7362]   fldigi XML-RPC port
```

Pair the radio via Bluetooth first, then bind RFCOMM:

```
rfcomm bind 0 <radio_bt_address>
aocbridge -r /dev/rfcomm0 -t serial -p /dev/ttyACM0
```

## Credit

- [benlink](https://github.com/khusmann/benlink) by Kyle Husmann
- [HTCommander](https://github.com/Ylianst/HTCommander) by Ylian Saint-Hilaire
