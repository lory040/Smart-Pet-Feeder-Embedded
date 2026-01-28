#  Smart Pet Feeder 

Sistem automat de hrănire controlat de Arduino, capabil să gestioneze porții și intervale de timp, cu salvarea setărilor în memoria permanentă (EEPROM).

## Detalii Tehnice & Logica Codului
* **Sistem de Dozare:** Folosește un Servomotor cu secvență de vibrație pentru a preveni blocarea hranei.
* **Managementul Energiei:** Utilizarea `servo.detach()` după hrănire pentru a prelungi viața motorului și a reduce consumul.
* **Memorie Non-Volatilă:** Salvează `portii` și `indexInterval` în EEPROM, astfel încât setările nu se pierd la pană de curent.
* **Interfață Utilizator:** Afișaj LCD I2C care arată în timp real numărul de porții și cronometrul până la următoarea masă.
* **Senzor Lipsă Hrană:** Monitorizare constantă prin `switchPin` cu alertă vizuală pe LCD și LED.

##  Mod de Utilizare
* **Buton Plus:** Modifică numărul de porții (1-8).
* **Buton Interval:** Schimbă timpul între mese (1, 2, 3 sau 5 minute - timp ales pentru testare).
* **Buton Start (Scurt):** Pornește cronometrul automat.
* **Buton Start (Lung - 2s):** Activează hrănirea manuală imediată.
