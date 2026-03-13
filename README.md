\# GRBL Multi-Pen Plotter Control (UNO + CNC Shield + Nano + Raspberry Pi)



\## Overview



This project modifies \*\*GRBL firmware\*\* to allow a CNC machine to control \*\*multiple pens using servo actuators\*\*. Instead of using a traditional spindle, the spindle and coolant control pins are repurposed as a \*\*3-bit signaling bus\*\* that selects which pen is active.



The system uses three controllers working together:



1\. \*\*Arduino UNO + CNC Shield\*\*

&#x20;  Runs a \*\*modified GRBL firmware\*\* that adds custom M-codes (`M100–M105`).

&#x20;  These M-codes toggle the spindle enable, spindle direction, and coolant outputs.



2\. \*\*Arduino Nano\*\*

&#x20;  Reads the output pins from the CNC shield and drives \*\*four servo motors\*\* that lift or lower pens.



3\. \*\*Raspberry Pi\*\*

&#x20;  Runs \*\*cncjs\*\* and sends G-code to GRBL over USB for remote control and plotting.



The result is a \*\*four-pen drawing machine\*\* capable of switching colors automatically during a plot.



\---



\# System Architecture



```

Raspberry Pi

&#x20; │

&#x20; │  (USB serial)

&#x20; ▼

Arduino UNO

Running modified GRBL

&#x20; │

&#x20; │ CNC Shield Outputs

&#x20; │

&#x20; ├── Spindle Enable  (D12)

&#x20; ├── Spindle Direction (D13)

&#x20; └── Coolant Flood (A3)

&#x20;         │

&#x20;         ▼

Arduino Nano

Servo Control Firmware

&#x20;         │

&#x20;         ▼

4 Servo Motors

Pen Lift Mechanisms

```



\---



\# Hardware Components



\### Controller



\* Arduino \*\*UNO\*\* running modified GRBL

\* Arduino \*\*Nano\*\* controlling servos



\### CNC Hardware



\* CNC Shield for Arduino UNO

\* Stepper drivers (A4988 / DRV8825 etc.)

\* Stepper motors for X/Y motion



\### Servo Hardware



\* 4 small servo motors (one per pen)



\### Host System



\* Raspberry Pi

\* \*\*cncjs\*\* for remote machine control



\---



\# Important Power Requirement



\*\*Do NOT power the servos directly from the Arduino.\*\*



Servos draw far more current than the Arduino regulator can supply and will cause:



\* resets

\* unstable servo motion

\* USB disconnects

\* possible damage to the board



\### Correct Power Setup



Use a \*\*separate 5V power supply\*\* for the servos.



```

External 5V Supply

&#x20;    │

&#x20;    ├── Servo VCC

&#x20;    └── Servo GND

&#x20;           │

&#x20;           └── Shared GND with Arduino Nano

```



Important notes:



\* Servo \*\*VCC must come from the external supply\*\*

\* \*\*Ground must be shared\*\* between the Nano and servo power supply



\---



\# Modified GRBL Firmware



The GRBL firmware was modified to add custom \*\*M-codes\*\* for pen control.



The modifications are located in:



```

grbl/gcode.c

```



A helper function was added:



```

user\_apply\_pattern(uint8\_t pattern, uint8\_t coolant\_on)

```



This function directly controls the spindle and coolant pins.



\---



\# Custom M-Codes



The following M-codes were added:



| M-Code | DIR | EN | Coolant | Purpose       |

| ------ | --- | -- | ------- | ------------- |

| M100   | 0   | 0  | ON      | Select pen 0  |

| M101   | 0   | 1  | ON      | Select pen 1  |

| M102   | 1   | 0  | ON      | Select pen 2  |

| M103   | 1   | 1  | ON      | Select pen 3  |

| M105   | X   | X  | OFF     | Lift all pens |



\---



\# Signal Bus



The CNC shield outputs are used as a \*\*3-bit communication bus\*\*:



| Signal            | Pin | Purpose       |

| ----------------- | --- | ------------- |

| Spindle Enable    | D12 | Pattern bit   |

| Spindle Direction | D13 | Pattern bit   |

| Coolant Flood     | A3  | System enable |



These three signals are read by the Arduino Nano.



```

Pattern bits → select pen

Coolant bit → enable / disable pen system

```



\---



\# Pattern Encoding



The pattern bits encode which pen should be active.



```

pattern = \[DIR EN]

```



| Pattern | DIR | EN | Pen   |

| ------- | --- | -- | ----- |

| 00      | 0   | 0  | Pen 1 |

| 01      | 0   | 1  | Pen 2 |

| 10      | 1   | 0  | Pen 3 |

| 11      | 1   | 1  | Pen 4 |



The Nano reads the 3-bit bus:



```

\[EN DIR COOL]

```



If coolant is \*\*OFF\*\*, all pens are lifted.



\---



\# Arduino Nano Servo Controller



The Nano monitors three input lines:



```

Spindle Enable  -> Nano D2

Spindle Direction -> Nano D3

Coolant Enable -> Nano D4

```



Based on the bit pattern it:



1\. Raises all pens

2\. Lowers the selected pen



Each pen has its own servo output pin.



Example mapping:



```

Servo Y -> D5

Servo C -> D6

Servo M -> D7

Servo K -> D8

```



Servos attach, move, then detach to reduce jitter and power draw.



\---



\# Raspberry Pi Control



The Raspberry Pi runs \*\*cncjs\*\* which provides:



\* Web UI

\* Remote G-code control

\* Job uploading

\* Serial communication with GRBL



Typical workflow:



1\. Generate drawing G-code

2\. Insert pen commands (`M100–M105`)

3\. Upload to cncjs

4\. Run job remotely



\---



\# Example G-Code



```

M100

G1 X10 Y10



M101

G1 X20 Y10



M102

G1 X20 Y20



M103

G1 X10 Y20



M105

```



This switches pens between drawing segments.



\---



\# Summary



This system creates a \*\*multi-pen plotting machine\*\* by:



\* modifying GRBL to add pen-selection M-codes

\* using spindle and coolant pins as a signaling bus

\* decoding that bus with an Arduino Nano

\* driving servo pen lifts

\* controlling everything remotely with a Raspberry Pi and cncjs



The design keeps GRBL motion control intact while adding \*\*simple, reliable tool selection\*\* for plotting applications.



