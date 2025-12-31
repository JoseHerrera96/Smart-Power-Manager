# GreenPower-OS

Firmware de demostración (simulación en C++) para un sistema embebido que ajusta su comportamiento según el nivel de batería y la carga de trabajo, usando modos de bajo consumo.

## Problem
Los sistemas embebidos fallan cuando la batería llega a niveles críticos o desperdician energía en tareas innecesarias.

## Solution
Un gestor de energía basado en software que extiende la vida útil de la batería mediante una máquina de estados que activa High, Low o Hibernate dependiendo de la batería y adapta el duty cycle de transmisión. Puede extender la autonomía hasta un 40% usando modos de reposo e interrupciones simuladas.

## Key Tech
- C++ (OOP para definir Power Modes)
- Low-power modes (Light/Deep Sleep simulados)
- ADC Voltage Monitoring simulado
- Interrupt Service Routines (ISR) simuladas por eventos

## Estado de energía y lógica
- High Performance (> 70%): transmite cada 1 s, CPU a máxima frecuencia.
- Power Save (20% - 70%): transmite cada 10 s, entra en Light Sleep entre lecturas.
- Emergency (< 20%): apaga periféricos no esenciales, baja el voltaje (simulado) y entra en Deep Sleep, despertando solo por eventos externos.
- Cálculo de consumo: el consumo estimado en mAh se calcula según el tiempo en cada estado: $mAh = mA \times horas$.

## Diagrama de estados (Mermaid)
```mermaid
stateDiagram-v2
    [*] --> High
    High --> High: batt > 70%
    High --> Low: batt <= 70%
    Low --> Low: 20% < batt <= 70%
    Low --> Hibernate: batt <= 20%
    Hibernate --> Low: batt recovers > 20% (evento)
    Low --> High: batt > 70% (evento/recarga)
```

Versión exportada en SVG: [assets/power_state_diagram.svg](assets/power_state_diagram.svg)

## Cómo probar (PC)
1) Instala un compilador C++17 (g++ o clang++).
2) Compila: `g++ -std=c++17 -O2 src/main.cpp -o greenpower`
3) Ejecuta: `./greenpower`

## Salida esperada
- Transiciones de modo según nivel de batería.
- Eventos de muestreo/transmisión a 1 s (High), 10 s (Low) y eventos raros en Hibernate.
- Resumen final de consumo y tiempo en cada estado.

## Archivos
- src/main.cpp: simulación completa con Battery, PowerMode y PowerScheduler.
- README.md: este documento.



