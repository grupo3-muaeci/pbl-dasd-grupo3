----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 19.10.2026 17:48:59
-- Design Name: 
-- Module Name: my_dc_reg - Behavioral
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
--use IEEE.std_logic_unsigned.all;
 
entity my_dc_reg is
port(
clk: in std_logic;
reset: in std_logic;
direccion: in std_logic;
duty_cycle: in std_logic_vector (31 downto 0);
freq_pwm: in std_logic_vector (16 downto 0);
pwm_dc_motor: out std_logic_vector (1 downto 0);
error_dc: out std_logic;
duty_cycle_sal: out std_logic_vector (31 downto 0)
);
end my_dc_reg;
 
architecture Behavioral of my_dc_reg is
 
signal pwm: std_logic;
signal selector: std_logic_vector (3 downto 0);
--signal duty_cycle: integer range 0 to 100;
 
signal contador_base: integer range 0 to 10000000;
signal pwm_tope: integer range 0 to 10000000;
type estado_pwm_nombre is (START, DUTY_0, DUTY_NO_0, PWM_1, PWM_0);
signal estado_pwm: estado_pwm_nombre;
signal freq_pwm_entero: integer range 0 to 100000;
signal frecuencia_pwm_flancos: integer range 0 to 100000000;
signal duty_cycle_entero: integer range 0 to 100;
 
begin
 
duty_cycle_sal<=duty_cycle;
 
process(direccion, pwm)
begin
if direccion='0' then
	pwm_dc_motor(0)<=pwm;
	pwm_dc_motor(1)<='0';
else
	pwm_dc_motor(1)<=pwm;
	pwm_dc_motor(0)<='0';
end if;
end process;
 
freq_pwm_entero<=to_integer(unsigned(freq_pwm));
 
process(duty_cycle)
begin
if unsigned(duty_cycle)>=0 and unsigned(duty_cycle)<=100 then
    duty_cycle_entero<=to_integer(unsigned(duty_cycle));
	error_dc<='0';
else
	duty_cycle_entero<=0;
	error_dc<='1';
end if;
end process;
 
-- frecuencia_pwm_flancos indica cuántos flancos del reloj del sistema hacen
-- falta para generar el periodo de PWM contando flancos 
frecuencia_pwm_flancos<=100000000/freq_pwm_entero;

-- pwm_tope expresa en flancos cuántos flancos debe estar la salida a 1
pwm_tope<=100000000/freq_pwm_entero*duty_cycle_entero/100;

process(clk, reset)
begin
if reset='1' then
	estado_pwm<=START;
elsif clk='1' and clk'event then
	case estado_pwm is
	--estado reset
	when START =>   contador_base<=0;
                	if  duty_cycle_entero=0 then
                        estado_pwm<=DUTY_0;
                	else
                        estado_pwm<=DUTY_NO_0;
                	end if;
	--estado de comienzo pero duty_cycle es 0%, o sea pwm inactivo todo el rato
	when DUTY_0 =>  contador_base<=1;
                	estado_pwm<=PWM_0;
	--estado que comienza con el pwm a 1
	when DUTY_NO_0 =>  contador_base<=1;
                	   estado_pwm<=PWM_1;
	--estado que rellena los 0 hasta el final
	when PWM_0 =>   contador_base<=contador_base+1;
                	if  contador_base<frecuencia_pwm_flancos then
                        estado_pwm<=PWM_0;
                	else
                    	if  duty_cycle_entero=0 then
                        	estado_pwm<=DUTY_0;
                    	else
                            estado_pwm<=DUTY_NO_0;
                    	end if;
                	end if;
	--estado que desarrolla el pwm a 1
	when PWM_1 =>   contador_base<=contador_base+1;
                	   if duty_cycle_entero=0 then
                	       estado_pwm<=DUTY_0;
                	   elsif  contador_base>=pwm_tope then
                            if  duty_cycle_entero=100 then
                                estado_pwm<=DUTY_NO_0;
                    	    else
                                estado_pwm<=PWM_0;
                    	    end if;
                	   else
                            estado_pwm<=PWM_1;
                	   end if;
	when others =>  estado_pwm<=START;
                	contador_base<=0;
	end case;
end if;
end process;
 
process(estado_pwm)
begin
case estado_pwm is
	when START => pwm<='0';
	when DUTY_0 => pwm<='0';
	when DUTY_NO_0 => pwm<='1';
	when PWM_0 => pwm<='0';
	when PWM_1 => pwm<='1';
	when others => pwm<='0';
end case;
end process;
 
end Behavioral;