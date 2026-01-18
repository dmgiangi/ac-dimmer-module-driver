# AC Dimmer PWM Control Module

Questo progetto implementa un firmware per **Arduino Nano (ATmega328P)** creato con **PlatformIO**. Lo scopo è controllare la luminosità di un carico in Corrente Alternata (AC) - come una lampada a incandescenza o un ventilatore - basandosi sul Duty Cycle di un segnale **PWM in ingresso**.

Il sistema è progettato per essere **non-bloccante**, utilizzando interrupt per la rilevazione dello Zero-Cross, interrupt "Pin Change" per la lettura del PWM e Timer hardware per il controllo di fase del TRIAC.

## ⚠️ AVVERTENZE DI SICUREZZA ⚠️

**PERICOLO: ALTA TENSIONE (110V/220V AC)**

Questo progetto prevede il collegamento alla rete elettrica domestica.
*   **Rischio di scossa elettrica letale.**
*   Non toccare mai i componenti mentre il circuito è alimentato.
*   Assicurarsi che il modulo Dimmer sia adeguatamente isolato (il lato a bassa tensione dell'Arduino deve essere isolato galvanicamente dalla rete AC, come avviene nei moduli RobotDyn tramite optoaccoppiatori).
*   Se non si ha esperienza con l'alta tensione, **NON** procedere.

---

## 🔌 Hardware Richiesto

*   **MCU**: Arduino Nano (o compatibile ATmega328P).
*   **Modulo Dimmer AC**: Modulo con rilevamento Zero-Cross e TRIAC (es. RobotDyn AC Light Dimmer).
*   **Sorgente PWM**: Un altro microcontrollore, un generatore di segnali, o un ricevitore RC (3.3V o 5V logic).

### Pinout

| Pin Arduino | Funzione | Descrizione |
| :--- | :--- | :--- |
| **D2** | **Zero-Cross (ZC)** | Ingresso interrupt (INT0). Segnala quando l'onda AC attraversa lo zero. |
| **D4** | **TRIAC Trigger** | Uscita. Invia l'impulso per accendere il TRIAC. |
| **D8** | **PWM Input** | Ingresso. Legge il segnale PWM esterno (Duty Cycle). |
| **GND** | Massa | Comune con il modulo Dimmer e la sorgente PWM. |
| **5V/VIN** | Alimentazione | Alimentazione per l'Arduino. |

---

## ⚙️ Funzionamento Software

Il firmware utilizza tre meccanismi principali basati su interrupt per garantire stabilità e fluidità:

1.  **Lettura PWM (Pin Change Interrupt - PCINT0)**:
    *   Monitora il pin **D8**.
    *   Misura il tempo in stato ALTO e il periodo totale per calcolare il Duty Cycle (0-100%) senza usare `pulseIn()` (che è bloccante).
2.  **Sincronizzazione Zero-Cross (INT0)**:
    *   Rileva il passaggio per lo zero della tensione di rete (100Hz o 120Hz).
    *   Reimposta il **Timer1** per sincronizzare l'accensione del TRIAC.
3.  **Controllo di Fase (Timer1)**:
    *   Il Timer1 conta un ritardo preciso basato sul livello di luminosità desiderato.
    *   Al termine del conteggio, scatta un interrupt che attiva il pin del TRIAC per 10 microsecondi.
    *   **Mappatura**:
        *   100% PWM -> Ritardo Minimo -> Massima Luminosità.
        *   0% PWM -> Ritardo Massimo -> Lampada Spenta.

### Struttura del Progetto

*   `src/main.cpp`: Logica principale, gestione degli interrupt hardware.
*   `lib/DimmerCalculator/`: Libreria logica separata per il calcolo dei ritardi (permette i test unitari).
*   `test/`: Unit test per verificare la logica di calcolo su PC (senza hardware).

---

## 🚀 Istruzioni per l'Uso

### 1. Clonare e Aprire
Clonare il repository e aprire la cartella con **VS Code** e l'estensione **PlatformIO**.

### 2. Configurazione (Opzionale)
Il file `platformio.ini` è preconfigurato per Arduino Nano (`nanoatmega328`).

### 3. Modalità Simulazione (Test Mode)
Se non hai una sorgente PWM collegata ma vuoi testare il dimmer (effetto "respiro"), puoi abilitare la modalità di test:
1.  Apri `src/main.cpp`.
2.  De-commenta la riga: `// #define TEST_MODE` (rimuovi `//`).
3.  Carica il firmware. La lampada aumenterà e diminuirà la luminosità ciclicamente.

### 4. Compilazione e Caricamento
Collegare l'Arduino via USB e cliccare sull'icona "Upload" di PlatformIO (freccia destra) o eseguire:
```bash
pio run -t upload
```

### 5. Esecuzione dei Test
Per verificare che la logica matematica sia corretta (esegue i test sul tuo PC, non su Arduino):
```bash
pio test -e native
```

---

## 📋 Note Tecniche

*   **Frequenza PWM**: Il sistema accetta un ampio range di frequenze PWM (da ~50Hz a ~1kHz), ma frequenze molto alte potrebbero ridurre la precisione della lettura software.
*   **Flickering (Sfarfallio)**: Sono stati implementati limiti di sicurezza (`MIN_DELAY_MICROS` e `MAX_DELAY_MICROS`) per evitare accensioni instabili vicino al punto di zero-crossing.

---

## Autore
Progetto generato da Gemini CLI Agent.
