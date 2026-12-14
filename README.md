![Project State](https://img.shields.io/badge/Project_State-Functional_Prototype-yellow)
![License](https://img.shields.io/badge/Licence-GNU%20GPL%20v3-red)

# Open-Motor-Controller
Open-Source Hardware Enterprise, open-source motor controller to be functional with many types of electric and hybrid vehicles

![Need a good photo of project to go here and link](docs/images/hero-photo.jpg)

## Project description

---

## Design Decisions & Methodology
Methodology section explaining the design decisions that went into it

### 1. Open Inverter Project vs VESC
* **Choice:** One of our initial design choices we faced was the decision to base our design off of the Open Inverter Project or VESC design, both open-source motor controller projects. 
* **Why:** Initially we began the project planning on taking reference from the Openinverter. This was because it had some benefits of being specific to automotive inverters which we were planning to test our project with, it integrated precharge sequencing logic, and it had native support for resolver feedback. However, we eventually switched over to using VESC as our reference. This was because VESC was much more extensively documented compared to Openinverter, VESC firmware would allow for the use of the VESC tool for a GUI, and it is natively compatible with standard STM32 chips compared to the Openinverter non-standard variants. Ultimately the VESC firmware allowed us to reference a much better documented project, work with more standard components, and utilize open-source tools that allow for easier testing and setup of the motor controller. 

### 2. XXXX
* **Choice:**
* **Why:**
* Modding **Note:** [Add something here if necessary otherwise delete]

---

## Bill of Materials (BOM)
| Component | Spec / Value | Qty | Est. Cost | Notes / Substitutions |
| :--- | :--- | :---: | :---: | :--- |
| PCB | 2-layer, 2oz copper | 1 | $5.00 | Gerber files in `/hardware` |
| MOSFETs | [e.g., IRFB4110] | 6 | $12.00 | Any TO-220 FET with <10mΩ Rds(on) |
| Bulk Capacitor | [e.g., 470uF 63V Low-ESR] | 2 | $2.00 | Must be rated ≥1.5x max supply voltage |
| Current Shunt | [e.g., 0.005Ω 2W] | 1 | $1.50 | Adjust gain in `config.h` if changed |
| Heatsink | [e.g., TO-220 clip-on] | 6 | $3.00 | Required for loads over 15A |

### Tools Required
- [ ] Soldering iron
- [ ] Multimeter
- [ ] Bench Power Supply
- [ ] ST-Link V2
- [ ] USB cable
- [ ] etc.

---

## Build & Setup Instructions
> [!CAUTION]
> High voltage elements were used and high RPM motors are used

Instructions for how to recreate the project
### Step 1: Order & Prep the PCB
1. Download schematic from xxx
2. Upload schematic to xxx

### Step 2: Solder the Components
1. Solder this
2. Solder that
3. Solder whatever else

### Step 3. Flash the Firmware
1. Download firmware from xxx
2. Upload firmware to xxx
3. Change these settings

## What's missing?
This project is only in its first semester of work and is not yet complete. What is currently here are our initial implementations which may have required some modifications from documents containing wiring or designs. This project will be continued into Spring of 2027 and completed then with full documentation that is accurate to our design. 
