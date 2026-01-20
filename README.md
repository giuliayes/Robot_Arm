# 🤖 AI Waste Sorter | Intelligent Robotic Arm

[![Hardware](https://img.shields.io/badge/Hardware-Arduino%20%7C%20ESP32--CAM-8e44ad.svg)](#)
[![Tech](https://img.shields.io/badge/Tech-Computer%20Vision%20%7C%20AI%20%7C%20Embedded-673ab7.svg)](#)
[![Status](https://img.shields.io/badge/Status-Functional%20Prototype-9b59b6.svg)](#)

<img src="https://github.com/user-attachments/assets/d7508960-3044-4f52-97d3-598d9ea3ebc7" align="left" width="350" style="margin-right: 20px;">

### 🎯 Project Overview
Manual waste sorting is labor-intensive and prone to error. This project features an autonomous robotic system designed to bridge the gap between **Embedded Systems** and **Artificial Intelligence**. 

Using real-time Computer Vision, the system identifies and sorts waste into specific categories like **Metal, Cardboard, and Plastic**, providing a scalable solution for smarter, more efficient recycling workflows.

<br clear="left"/>

---

## ⚙️ Core Solution
Our approach combines high-level visual intelligence with precise mechanical control:
* **Visual Recognition:** ML-powered classification via camera feed.
* **Robotic Manipulation:** Multi-DOF (Degrees of Freedom) arm for physical sorting.
* **Hybrid Architecture:** Efficient communication between **ESP32-CAM** (The Brain) and **Arduino Uno** (The Muscle).

## 🛠️ System Workflow
The system operates through a 5-step autonomous pipeline:

1.  **Detection** 🔍: Identifying the presence of an object in the workspace.
2.  **Classification** 🧠: Processing the image to identify material type.
3.  **Communication** 📡: Transmitting data from the ESP32 to the Arduino.
4.  **Manipulation** 🦾: Engaging the robotic gripper.
5.  **Sorting** ♻️: Depositing the item into the correct container.

---

## 💻 Tech Stack
| Component | Technology |
| :--- | :--- |
| **Vision & AI** | ESP32-CAM, TensorFlow Lite / Edge Impulse |
| **Control Logic** | Arduino Uno (C++) |
| **Actuation** | Servo Motors (Multi-DOF) |
| **Communication** | UART Serial / I2C |

---

## 🚀 Future Improvements
* [ ] Implementation of a conveyor belt system.
* [ ] Cloud logging for real-time recycling statistics.
* [ ] Expanded dataset for more waste categories (Glass, Organic).

---
*Developed as a project merging AI and Robotics to build a cleaner future.*
