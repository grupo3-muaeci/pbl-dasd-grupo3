# PBL DASD - Grupo 3: regulación de velocidad de un motor DC con FPGA

Proyecto de la asignatura Diseño Avanzado de Sistemas Digitales (MUAECI). Control de velocidad de un motor DC con reductora 120:1 y sensor Hall desde una PYNQ-Z2 (Zynq xc7z020clg400-1), con Vivado y Vitis 2025.2.

La aplicación final tiene un menú en el OLED con varios modos (manual, consigna por botones, por temperatura, por distancia y por potenciómetro), seis reguladores PI a elegir, el servo como velocímetro y un juego en el modo libre.

La memoria del proyecto está en `docs/Memoria_PBL_Grupo3.pdf`.

## Carpetas

| Carpeta | Contenido |
|---|---|
| `regulacion_motor_dc/` | Proyecto de Vivado del diseño final y su XSA (`XSA_PBL_regulacion.xsa`) |
| `motor_lazo_abierto/` | Proyecto de Vivado de la primera parte (lazo abierto) |
| `vitis/` | Workspace de Vitis: plataforma `PLAT_PBL_regulacion` y aplicación `APP_PBL_regulacion` |
| `ip_repo/` | IPs del grupo y el regulador PI del profesor (`REG_PI_v1_0`). `Catalogo_IPs_G3.docx` describe los registros y puertos de cada IP |
| `matlab/` | Modelado del motor, diseño de los reguladores PI y proyecto de HDL Coder |
| `datos/` | Datos medidos en la placa |
| `docs/` | Memoria, enunciados y capturas del diseño de bloques y del timing |

## Cómo abrirlo

1. Vivado: abrir `regulacion_motor_dc/regulacion_motor_dc.xpr`. Los IPs se cargan desde `ip_repo/`, por eso las carpetas deben quedarse donde están.
2. Vitis: abrir la carpeta `vitis/` como workspace, compilar primero la plataforma y después la aplicación.
3. Programar la PYNQ-Z2 desde Vitis.

Las carpetas que generan Vivado y Vitis al compilar no están en el repositorio.
