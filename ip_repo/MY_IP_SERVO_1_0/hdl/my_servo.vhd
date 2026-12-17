----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 28.10.2026 15:26:19
-- Design Name: 
-- Module Name: my_servo - Behavioral
-- Project Name: 
-- Target Devices: 
-- Tool Versions: 
-- Description: 
-- 
-- Dependencies: 
-- 
-- Revision:
-- Revision 0.01 - File Created
-- Additional Comments:
-- 
----------------------------------------------------------------------------------

library IEEE;
use IEEE.std_logic_1164.all;
use IEEE.numeric_std.all;

entity my_servo is
port(
clk: in std_logic;
reset: in std_logic;
pos_grados: in std_logic_vector (7 downto 0);
frecuencia_pwm: in std_logic_vector (9 downto 0); -- en Hz, ya no se usa: el PWM va fijo a 50 Hz
tipo_servo: in std_logic_vector (2 downto 0);
servo_pwm: out std_logic;
error_pos_grados: out std_logic
);
end my_servo;

architecture Behavioral of my_servo is

signal contador_base: integer range 0 to 2500000;
signal pwm_tope: integer range 0 to 12500000;
signal pwm_tope_activo: integer range 0 to 12500000; -- capturado al inicio de cada periodo de 20 ms
signal estado: std_logic_vector (2 downto 0);
signal frecuencia_pwm_flancos: integer range 0 to 125000000;
signal pos_grados_entero: integer range 0 to 180;


begin

-- Recorte seguro de pos_grados a 0..180 y aviso de error si se pasa de 180
process(pos_grados)
begin
if unsigned(pos_grados) > 180 then
    pos_grados_entero <= 180;
    error_pos_grados <= '1';
else
    pos_grados_entero <= to_integer(unsigned(pos_grados));
    error_pos_grados <= '0';
end if;
end process;

-- anchura total del pwm en pulsos: 100 MHz / 50 Hz = 2000000 flancos = 20 ms.
-- Es una constante (antes se dividia 100 MHz entre el registro frecuencia_pwm,
-- una division con divisor variable que ocupa mucho y es lenta)
frecuencia_pwm_flancos<=2000000;

-- Duracion del pulso
process(tipo_servo, pos_grados_entero) -- (antes solo tipo_servo: en simulacion no seguia a pos_grados)
begin
case tipo_servo is
when "000" => -- pulso de 1 ms a 2 ms
                pwm_tope<=100000+555*pos_grados_entero;
when "001" => -- pulso de 0,5 ms a 2,5 ms SG90
                pwm_tope<=50000+1111*pos_grados_entero;
when "010" => -- pulso de 0,3 ms a 2,3 ms FUTABA 3003
                pwm_tope<=30000+1111*pos_grados_entero;
-- en los casos libres se pueden poner otros pulsos                
when others =>  pwm_tope<=0;
end case;
end process;                

process(clk, reset)
begin
if reset='1' then
estado<="000";
contador_base<=0;
pwm_tope_activo<=0;
elsif clk='1' and clk'event then
    case estado is
    --estado reset / inicio de periodo: captura pwm_tope para todo el ciclo de 20 ms
    when "000" =>   contador_base<=0;
                    pwm_tope_activo<=pwm_tope;
                    estado<="001";
                                                       
    when "001" =>   contador_base<=contador_base+1;
                    if contador_base>=pwm_tope_activo then
                        estado<="010";
                    end if;
    when "010" =>   contador_base<=contador_base+1;
                    if  contador_base>=frecuencia_pwm_flancos then 
                        estado<="000";
                    end if;
    when others =>  estado<="000";
                    contador_base<=0;
    end case;
end if;
end process;

process(estado)
begin
case estado is
    when "000" => servo_pwm<='0';
    when "001" => servo_pwm<='1';
    when "010" => servo_pwm<='0';
    when others => servo_pwm<='0';
end case;
end process;

end Behavioral;