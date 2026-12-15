![Project State](https://img.shields.io/badge/Project_State-Functional_Prototype-yellow)
![License](https://img.shields.io/badge/Licence-GNU%20GPL%20v3-red)

# Open-Motor-Controller
Developed under the Michigan Technological University Open Source Hardware Enterprise (oshe.io).

<img src="Motor_Controller_Photo.jpeg" alt="Motor controller attached to inverter and motor" width="850">

## Project Description

**Open Motor Controller** is a low-cost, open-source driver board designed to replace the proprietary control boards inside used electric and hybrid vehicle (EV/HEV) inverters. Salvaged automotive inverters are inexpensive and highly capable, but their locked-down factory electronics make them difficult to repurpose. This board provides a flexible, well-documented alternative compatible with multiple common automotive inverter platforms across a wide range of low voltages.

By handling three-phase motor control, system monitoring, and external control interfaces within defined voltage and current limits, Open Motor Controller makes high-power inverter hardware accessible for electric go-karts, DIY EVs, variable frequency drives (VFDs), power rectification, and renewable energy applications.

---

## Design Decisions & Methodology

### 1. Open Inverter Project vs VESC
* **Choice:** One of our initial design choices we faced was the decision to base our design off of the Open Inverter Project or VESC design, both open-source motor controller projects. 
* **Why:** Initially we began the project planning on taking reference from the Openinverter. This was because it had some benefits of being specific to automotive inverters which we were planning to test our project with, it integrated precharge sequencing logic, and it had native support for resolver feedback. However, we eventually switched over to using VESC as our reference. This was because VESC was much more extensively documented compared to Openinverter, VESC firmware would allow for the use of the VESC tool for a GUI, and it is natively compatible with standard STM32 chips compared to the Openinverter non-standard variants. Ultimately the VESC firmware allowed us to reference a much better documented project, work with more standard components, and utilize open-source tools that allow for easier testing and setup of the motor controller. 

### 2. XXXX
* **Choice:**
* **Why:**
* Modding **Note:** [Add something here if necessary otherwise delete]

---

## Bill of Materials (BOM)

### Open Driver ESC

| Component | Part Number | Qty |
| :--- | :--- | :---: |
| Capacitor 15pF (0603) | [CC0603JRNPO9BN150](https://www.digikey.com/en/products/detail/yageo/CC0603JRNPO9BN150/302794) | 2 |
| Capacitor 2.2uF (0805) | [CL21B225KAFNNNE](https://www.digikey.com/en/products/detail/samsung-electro-mechanics/CL21B225KAFNNNE/3888612) | 8 |
| Capacitor 100nF (0603) | [CC0603KRX7R9BB104](https://www.digikey.com/en/products/detail/yageo/CC0603KRX7R9BB104/2103082) | 1 |
| Capacitor 4.7nF (0603) | [CC0603KRX7R9BB472](https://www.digikey.com/en/products/detail/yageo/CC0603KRX7R9BB472/302817) | 3 |
| Capacitor 0.1uF (0603) | [CC0603KRX7R9BB104](https://www.digikey.com/en/products/detail/yageo/CC0603KRX7R9BB104/2103082) | 8 |
| Capacitor 100nF (0603) | [CC0603KRX7R9BB104](https://www.digikey.com/en/products/detail/yageo/CC0603KRX7R9BB104/2103082) | 2 |
| Capacitor 22uF (1206) | [CL31A226MAHNNNE](https://www.digikey.com/en/products/detail/samsung-electro-mechanics/CL31A226MAHNNNE/10479850) | 4 |
| Capacitor 33pF (0603) | [CC0603JRNPO9BN330](https://www.digikey.com/en/products/detail/yageo/CC0603JRNPO9BN330/302798) | 1 |
| LED R_LED (0603) | [LTST-C190KRKT](https://www.digikey.com/en/products/detail/liteon/LTST-C190KRKT/386817) | 1 |
| LED G_LED (0603) | [LTST-C190KGKT](https://www.digikey.com/en/products/detail/liteon/LTST-C190KGKT/386815) | 1 |
| LED (0603) | [LTST-C190KSKT](https://www.digikey.com/en/products/detail/liteon/LTST-C190KSKT/386819) | 3 |
| LED R_BLUE (0603) | [LTST-C190TBKT](https://www.digikey.com/en/products/detail/liteon/LTST-C190TBKT/388529) | 1 |
| USB-C Receptacle 16P | [USB4110-GF-A](https://www.digikey.com/en/products/detail/gct/USB4110-GF-A/10384547) | 1 |
| Main Connector (CONN24) | [1318853-2](https://www.digikey.com/en/products/detail/te-connectivity-amp-connectors/1318853-2/2273521) | 1 |
| Current Conn (JST XH 3-pos) | [B3B-XH-A(LF)(SN)](https://www.digikey.com/en/products/detail/jst-sales-america-inc/B3B-XH-A/1651046) | 2 |
| Phoenix MKDS 5mm 2-pos | [1715721](https://www.digikey.com/en/products/detail/phoenix-contact/1715721/260631) | 1 |
| SWD (JST XH 5-pos) | [B5B-XH-A(LF)(SN)](https://www.digikey.com/en/products/detail/jst-sales-america-inc/B5B-XH-A/1530483) | 1 |
| SERVO (JST XH 3-pos) | [B3B-XH-A(LF)(SN)](https://www.digikey.com/en/products/detail/jst-sales-america-inc/B3B-XH-A/1651046) | 1 |
| COMM (JST XH 8-pos) | [B8B-XH-A(LF)(SN)](https://www.digikey.com/en/products/detail/jst-sales-america-inc/B8B-XH-A/1651049) | 1 |
| ENCODER (JST XH 6-pos) | [B6B-XH-A(LF)(SN)](https://www.digikey.com/en/products/detail/jst-sales-america-inc/B6B-XH-A/1000381) | 1 |
| Conn 1x04 Socket (JST XH) | [B4B-XH-A(LF)(SN)](https://www.digikey.com/en/products/detail/jst-sales-america-inc/B4B-XH-A/1651047) | 1 |
| NRF24L01 Module Socket | [PPTC042LFBN-RC](https://www.digikey.com/en/products/detail/sullins-connector-solutions/PPTC042LFBN-RC/810211) | 1 |
| Inductor 4.9uH (SPM10065) | [SPM10065VC-4R7M-D](https://www.digikey.com/en/products/detail/tdk/SPM10065VC-4R7M-D/24759091) | 1 |
| Resistor 5k 0.1% 1/10W (0603) | [RT0603BRE075KL](https://www.digikey.com/en/products/detail/yageo/RT0603BRE075KL/7708365) | 2 |
| Resistor 100k 1% 1/10W (0603) | [RC0603FR-07100KL](https://www.digikey.com/en/products/detail/yageo/RC0603FR-07100KL/726889) | 9 |
| Resistor 499k 1% 1/10W (0603) | [RC0603FR-07499KL](https://www.digikey.com/en/products/detail/yageo/RC0603FR-07499KL/727267) | 1 |
| Resistor 1k 1% 1/10W (0603) | [RC0603FR-071KL](https://www.digikey.com/en/products/detail/yageo/RC0603FR-071KL/726843) | 6 |
| Resistor 220 1% 1/10W (0603) | [RC0603FR-07220RL](https://www.digikey.com/en/products/detail/yageo/RC0603FR-07220RL/727061) | 3 |
| Resistor 2k 1% 1/10W (0603) | [RC0603FR-072KL](https://www.digikey.com/en/products/detail/yageo/RC0603FR-072KL/727009) | 3 |
| Resistor 500 1% 1/10W (0603) | [RT0603BRC07500RL](https://www.digikey.com/en/products/detail/yageo/RT0603BRC07500RL/7708292) | 2 |
| Resistor 10k 1% 1/10W (0603) | [RC0603FR-0710KL](https://www.digikey.com/en/products/detail/yageo/RC0603FR-0710KL/726880) | 2 |
| Resistor 22 1% 1/10W (0603) | [RMCF0603FT22R0](https://www.digikey.com/en/products/detail/stackpole-electronics-inc/RMCF0603FT22R0/1760726) | 2 |
| Resistor 9.09k 1% 1/10W (0603) | [RC0603FR-079K09L](https://www.digikey.com/en/products/detail/yageo/RC0603FR-079K09L/727418) | 1 |
| Resistor 10 1% 1/10W (0603) | [RC0603FR-0710RL](https://www.digikey.com/en/products/detail/yageo/RC0603FR-0710RL/726879) | 1 |
| Resistor 40.2k 1% 1/10W (0603) | [RC0603FR-0740K2L](https://www.digikey.com/en/products/detail/yageo/RC0603FR-0740K2L/727221) | 1 |
| Resistor 20k 1% 1/10W (0603) | [RC0603FR-0720KL](https://www.digikey.com/en/products/detail/yageo/RC0603FR-0720KL/727040) | 1 |
| Resistor 7.5k 1% 1/10W (0603) | [RC0603FR-077K5L](https://www.digikey.com/en/products/detail/yageo/RC0603FR-077K5L/727366) | 1 |
| STM32F405RGTx | [STM32F405RGT6](https://www.digikey.com/en/products/detail/stmicroelectronics/STM32F405RGT6/2760634) | 1 |
| TLV9062 | [TLV9062IDR](https://www.digikey.com/en/products/detail/texas-instruments/TLV9062IDR/8133069) | 1 |
| TCAN330G | [TCAN330GD](https://www.digikey.com/en/products/detail/texas-instruments/TCAN330GD/5820468) | 1 |
| MP2315SGJ-Z | [MP2315SGJ-Z](https://www.digikey.com/en/products/detail/monolithic-power-systems-inc/MP2315SGJ-Z/5292150) | 1 |
| AMS1117-3.3 SOT-223 | [AMS1117-3.3 SOT-223](https://www.digikey.com/en/products/detail/shenzhen-slkormicro-semicon-co-ltd/AMS1117-3-3-SOT-223/21853079) | 1 |
| ABM3-8.000MHZ-B4Y-T | [ABM3-8.000MHZ-B4Y-T](https://www.digikey.com/en/products/detail/abracon-llc/ABM3-8-000MHZ-B4Y-T/1222921) | 1 |

### Encoder Board

| Component | Part Number | Qty |
| :--- | :--- | :---: |
| 3.3nF cap | [CL10B332KB8NNNC](https://www.digikey.com/en/products/detail/samsung-electro-mechanics/CL10B332KB8NNNC/3887416) | 10 |
| 1uF cap | [UMK107AB7105KA-T](https://www.digikey.com/en/products/detail/taiyo-yuden/UMK107AB7105KA-T/3660085) | 20 |
| 0.1uF cap | [C0603C104K5RACTU](https://www.digikey.com/en/products/detail/kemet/C0603C104K5RACTU/1465594) | 20 |
| 1nF cap | [C0603C102K5RACTU](https://www.digikey.com/en/products/detail/kemet/C0603C102K5RACTU/411081) | 20 |
| 100pF cap | [GRM1885C1H101JA01D](https://www.digikey.com/en/products/detail/murata-electronics/GRM1885C1H101JA01D/586921) | 50 |
| 120pF cap | [C0603C121J5GACTU](https://www.digikey.com/en/products/detail/kemet/C0603C121J5GACTU/411064) | 50 |
| TVS diode | [SP1326-01LTG](https://www.digikey.com/en/products/detail/littelfuse-inc/SP1326-01LTG/8017923) | 10 |
| connector pins | [1123343-1](https://www.digikey.com/en/products/detail/te-connectivity-amp-connectors/1123343-1/1287953) | 40 |
| Cable connector | [936348-1](https://www.digikey.com/en/products/detail/te-connectivity-amp-connectors/936348-1/2273477) | 3 |
| PCB mount connector | [1318772-2](https://www.digikey.com/en/products/detail/te-connectivity-amp-connectors/1318772-2/2187719) | 3 |
| op-Amp | [TLV9062IDR](https://www.digikey.com/en/products/detail/texas-instruments/TLV9062IDR/7364940) | 6 |
| 3.3V reg | [AZ1117CH-3.3TRG1](https://www.digikey.com/en/products/detail/diodes-incorporated/AZ1117CH-3-3TRG1/4470985) | 3 |
| Exciter driver | [TPA6211A1TDGNRQ1](https://www.digikey.com/en/products/detail/texas-instruments/TPA6211A1TDGNRQ1/2687261) | 3 |
| Switch | [EG1213](https://www.digikey.com/en/products/detail/e-switch/EG1213/101735) | 3 |
| Button | [PTS526SM15SMTR2 LFS](https://www.digikey.com/en/products/detail/c-k/PTS526SM15SMTR2-LFS/10056625) | 6 |
| Test points | [36-5006-ND](https://www.digikey.com/en/products/detail/keystone-electronics/5006/255330) | 10 |

### Tools Required
- [ ] Soldering iron
- [ ] Multimeter
- [ ] Bench Power Supply
- [ ] ST-Link V2
- [ ] USB C cable
- [ ] Computer/Laptop
- [ ] Wench/Ratchet Wrench set
- [ ] VESC Tool (https://vesc-project.com/vesc_tool)
- [ ] VS Code or other program editor

---

## Build & Setup Instructions
> [!CAUTION]
> High voltage elements were used, and high RPM motors are used. When working with these elements it is important to wear proper PPE (Safety Glasses and Rubber Gloves), ensure moving elements are secured well, and keep emergency equipment like fire extinguishers and first-aid kits nearby.

Instructions for how to recreate the project
### Step 1: Order & Prep the PCB
1. Download pcb gerbers from github
2. Upload to jlcPCB or PCBway or another board production site
3. Order components in BOM from digikey or other part distributor

### Step 2: Solder the Components
1. Solder the components onto the PCB per the schematic details

### Step 3. Flash the Firmware
1. Download oshe_vesc.hex and upload it using a STLink
2. Connect to the board via usbC and use the Vesc Tool to change settings and check status

### Step 4. The inverter stuff
1. Open the inverter and remove the original control board. The only thing needed is the fet boards, current sensors, and the large capacitor
2. Modify the current sensors to use JST-PH 3 pin connectors
3. Connect the fet boards and current sensors to the control boards using the updated wiring and original wiring for the fet boards

### Step 5. Power Connections and VESC Tool setup
1. After connecting a motor connect power to the inverter 30-60V for testing using a current limited supply
2. Connect 12V to the control board
3. Use the FOC learn in Vesc Tool to test if it works
4. If its not working its most likely the current sensors, use "terminal_phase_map 20 0.05" in terminal to test the current sensors

If the motor is still not functioning, check through the VESC settings to make sure configuration is correct.

*To reiterate this project is still under construction and test. Some elements may have not been fully tested or not functioning as expected. Additional troubleshooting and setup will be documented as project faces issues and the best configuration is identified.*

## Safety Procedure
Start by choosing a location that is open without the ability to conduct electricity or easily catch fire. Put on PPE(the safety glasses and rubber gloves) and have a fire extinguisher nearby should any unexpected issues arise. Secure the motor to a testing surface either using bolts and nuts to attack it to a large piece of plywood (2 foot x 2 foot) or clamping it down to a testing bench. Before connecting power ensure all connections are correct against the building instructions, if wires appear to be loose resolder them before further testing. Over uncovered connection points cover  them with pieces of electrical tape. After ensuring all connections are correct, set the power to the minimum in the user interface. Before starting the motor ensure that there is space (at least 1.5 feet) between anyone and the motor. Connect the power source and run the code, should an issue occur stop the code, back away and use the fire extinguisher should a fire occur, wait at least 10 minutes after the motor stops spinning before approaching to disconnect the battery then the motor. Only work on the system when it is disconnected from the battery or motor.

Moving parts of this project such as the motor will cease function as its default fail-state. Loss of communication or power will stop the motor from function. High powered components such as the large capacitors will hold charge and should be left to discharge before interacting.

## What's missing?
This project is only in its first semester of work and is not yet complete. What is currently here are our initial implementations which may have required some modifications from documents containing wiring or designs. This project will be continued into Spring of 2027 and completed then with full documentation that is accurate to our design. Our design will meet all quality standards and feature a clean look that is fully functional under repeated tests. The documentation will also clearly explain each step necessary in detail for recreation.

## Quality Standards
Here is a link to our quality standards of our project as of the Fall semester of 2026.
https://docs.google.com/spreadsheets/d/16wcf_hDCbGqDCjawfbDXIlanGk3w-VTTcZpI0uHG2A0/edit?usp=sharing

## Checklist for Project ENT 4950/60
Here is a link to our ENT 4950/60 checkoff list for the Fall semester of 2026.
https://docs.google.com/document/d/1Ag63-UO84opPw2Pj514QPLeaMcOA9cD4ad69DrnaGGc/edit?usp=sharing
