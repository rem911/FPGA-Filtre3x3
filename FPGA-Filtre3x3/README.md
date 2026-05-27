#  Filtre 3×3 sur image N&B — FPGA DE1-SoC / 3×3 Filter on Grayscale Image

<p align="center">
  <img src="docs/lcd_result.jpeg" width="600" alt="Résultat LCD / LCD Result"/>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/FPGA-DE1--SoC-blue?style=flat-square"/>
  <img src="https://img.shields.io/badge/Verilog-IP%20Avalon-orange?style=flat-square"/>
  <img src="https://img.shields.io/badge/NIOS2-SoC-green?style=flat-square"/>
  <img src="https://img.shields.io/badge/Quartus-Prime%20Lite%2018.1-red?style=flat-square"/>
  <img src="https://img.shields.io/badge/Speedup-1.55x-brightgreen?style=flat-square"/>
</p>

---

## 🇫🇷 Français

### Description

Projet académique IE.2409 — Implémentation d'un **filtre de convolution 3×3** sur image N&B (Lena 256×256) sur carte **FPGA DE1-SoC (Cyclone V)**. Le projet réalise une accélération matérielle en déportant le calcul pixel par pixel vers une **IP Verilog** connectée au processeur **NIOS2** via le bus **Avalon Memory Mapped**.

### Résultats

| Version | Temps (ms/frame) | img/sec | Speedup |
|---|---|---|---|
| C pur NIOS2/e | 444 724 | 0.11 | 1.0x (référence) |
| **C + IP Verilog NIOS2/e** | **286 208** | **0.17** | **1.55x ✅** |

### Fonctionnalités

- ✅ Filtre de netteté 3×3 implémenté en C pur
- ✅ IP Verilog avec interface Avalon Memory Mapped Slave
- ✅ Machine à états 14 états — calcul en 10 cycles d'horloge
- ✅ Coefficients paramétrables en format virgule fixe Q4.8
- ✅ Affichage côte à côte : image originale + image filtrée sur LCD
- ✅ Mesure de performances avec compteur hardware NIOS2

### Architecture du filtre

Le filtre de netteté (*sharpening*) utilisé :

```
| 0  -1   0 |
|-1   5  -1 |
| 0  -1   0 |
```

### Structure du projet

```
📁 FPGA-Filtre3x3/
├── 📁 src/
│   ├── 📁 verilog/
│   │   └── MyIP_filtre3x3.v     ← IP Verilog (machine à états, Avalon)
│   └── 📁 c/
│       └── hello_world.c        ← Programme C (versions SW et HW)
├── 📁 docs/
│   ├── lcd_result.jpeg          ← Photo du résultat sur l'écran LCD
│   ├── Rapport1_Semaine1.docx   ← Programme C + mesures
│   ├── Rapport2_Semaine2.docx   ← IP Verilog + intégration
│   └── Rapport3_Final.docx      ← Version complète + performances
├── 📁 results/
│   ├── mesure_sw.png            ← Capture console C pur (444 724 ms)
│   └── mesure_hw.png            ← Capture console C + IP (286 208 ms)
└── README.md
```

### Prérequis

- Carte **DE1-SoC** (Cyclone V 5CSXFC6D6F31C6)
- **Quartus Prime Lite 18.1** (ou supérieur)
- **NIOS2 Software Build Tools** (Eclipse)
- Câble **USB-Blaster II**

### Installation et utilisation

**1. Ouvrir le projet Quartus**
```
Quartus → File → Open Project → HW/DE10_SYSLCD.qpf
```

**2. Ajouter l'IP au projet**
```
Project → Add/Remove Files → ajouter src/verilog/MyIP_filtre3x3.v
```

**3. Intégrer dans Platform Designer**
- Tools → Platform Designer
- Créer le composant depuis `MyIP_filtre3x3.v`
- Connecter au bus Avalon du Processor
- Assigner les adresses (adresse base : 0x04000000)
- Generate HDL → compiler

**4. Programmer la carte**
```
Tools → Programmer → Start
```

**5. Compiler et lancer dans Eclipse**
```
1. File → New → Nios II Application and BSP from Template
2. Copier hello_world.c dans le projet
3. Generate BSP → Build → Run As → Nios II Hardware
```

**6. Basculer entre version SW et HW**

Dans `hello_world.c`, ligne 78 :
```c
#define My_Function  My_Function_SW   // Version C pur
#define My_Function  My_Function_HW   // Version IP hardware
```

### Carte des registres de l'IP

| Adresse | Opération | Description |
|---|---|---|
| 0x0 (R) | VERSION | Retourne 0xDE10_F301 |
| 0x1 (R) | RÉSULTAT | Pixel filtré [7:0] |
| 0x1–0x9 (W) | COEFn | Coefficients Q4.8 (13 bits) |
| 0xA (W) | PIXELn | [11:8]=index, [7:0]=valeur |
| 0xB (W) | TRIGGER | Déclenche le calcul |

---

## 🇬🇧 English

### Description

Academic project IE.2409 — Implementation of a **3×3 convolution filter** on a grayscale image (Lena 256×256) on a **DE1-SoC FPGA board (Cyclone V)**. The project achieves hardware acceleration by offloading pixel-by-pixel computation to a **Verilog IP core** connected to the **NIOS2 processor** via the **Avalon Memory Mapped bus**.

### Results

| Version | Time (ms/frame) | FPS | Speedup |
|---|---|---|---|
| Pure C on NIOS2/e | 444 724 | 0.11 | 1.0x (baseline) |
| **C + Verilog IP NIOS2/e** | **286 208** | **0.17** | **1.55x ✅** |

### Features

- ✅ 3×3 sharpening filter implemented in pure C
- ✅ Verilog IP with Avalon Memory Mapped Slave interface
- ✅ 14-state FSM — computation in 10 clock cycles
- ✅ Parameterizable coefficients in Q4.8 fixed-point format
- ✅ Side-by-side display: original + filtered image on LCD
- ✅ Performance measurement with NIOS2 hardware counter

### Filter Kernel

The sharpening filter used:

```
| 0  -1   0 |
|-1   5  -1 |
| 0  -1   0 |
```

Sum of coefficients = 1 → preserves global brightness.

### Prerequisites

- **DE1-SoC** board (Cyclone V 5CSXFC6D6F31C6)
- **Quartus Prime Lite 18.1** (or higher)
- **NIOS2 Software Build Tools** (Eclipse)
- **USB-Blaster II** cable

### Quick Start

```bash
# 1. Open Quartus project
# File → Open Project → HW/DE10_SYSLCD.qpf

# 2. Add IP to project
# Project → Add/Remove Files → src/verilog/MyIP_filtre3x3.v

# 3. Compile
# Processing → Start Compilation

# 4. Program board
# Tools → Programmer → Start

# 5. Build & run in Eclipse
# Run As → Nios II Hardware
```

### IP Register Map

| Address | Operation | Description |
|---|---|---|
| 0x0 (R) | VERSION | Returns 0xDE10_F301 |
| 0x1 (R) | RESULT | Filtered pixel [7:0] |
| 0x1–0x9 (W) | COEFn | Q4.8 coefficients (13-bit signed) |
| 0xA (W) | PIXELn | [11:8]=index, [7:0]=value |
| 0xB (W) | TRIGGER | Starts computation |

### Fixed-Point Format Q4.8

Coefficients are encoded as 13-bit signed integers in Q4.8 format:

```c
#define Q48(x)  ((int)((x) * 256.0f) & 0x1FFF)

// Examples:
// Q48(0)  =    0
// Q48(-1) = -256  (0x1F00 in 13-bit two's complement)
// Q48(5)  = 1280  (0x500)
```

---

## 📊 Performance Analysis

The 1.55x speedup comes from:
1. **Hardware multiplications**: The Verilog IP uses dedicated DSP blocks (9 used) for 1-cycle multiplications, vs software decomposition on NIOS2/e
2. **Reduced instruction count**: The C program no longer executes the 9 multiplications and saturation comparisons

The speedup is limited by Avalon bus latency: 11 transactions per pixel (9 pixel writes + 1 trigger + 1 read).

---

## 🔧 FPGA Resource Utilization

| Resource | Usage |
|---|---|
| Logic ALMs | 3 002 / 41 910 (7%) |
| Registers | 4 619 |
| Pins | 102 / 499 (20%) |
| Block Memory | 1 730 944 / 5 662 720 (31%) |
| DSP Blocks | 9 / 112 (8%) |

---

## 📚 References

- Terasic DE1-SoC User Manual
- Intel NIOS2 Processor Reference Guide
- Avalon Interface Specifications — Intel FPGA
- IE.2409 MicroProjets Course — ISEP 2026

---

<p align="center">
  Projet réalisé Par Ivan Simo dans le cadre du cours IE.2409 — ISEP 2026<br/>
  Project carried out as part of course IE.2409 — ISEP 2026
</p>
