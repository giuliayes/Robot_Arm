Scopul acestui proiect este realizarea unui sistem robotic capabil sa recunoasca si sa
sorteze deseuri in mai multe categorii (demo: metal, carton, plastic), folosind tehnici
de inteligenta artificiala si sisteme embedded.
Problema abordata este automatizarea procesului de sortare a deseurilor, care este in
mod obisnuit realizat manual sau semi-automat.
![project_setup](https://github.com/user-attachments/assets/d7508960-3044-4f52-97d3-598d9ea3ebc7)

Solutia propusa combina:
• recunoastere vizuala folosind un model de machine learning;
• un brat robotic cu mai multe grade de libertate;
• comunicare intre Arduino Uno si ESP32-CAM.
Cerintele proiectului la nivel high-level au fost:
1. detectarea prezentei unui obiect;
2. clasificarea tipului de deseu;
3. transmiterea rezultatului clasificarii;
4. manipularea fizica a obiectului;
5. plasarea acestuia in containerul corespunzator.
