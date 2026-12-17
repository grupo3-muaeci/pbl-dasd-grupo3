----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 19.10.2026 17:48:59
-- Design Name: 
-- Module Name: my_dc_reg_div - Behavioral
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
 
entity my_dc_reg_div is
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
end my_dc_reg_div;
 
architecture Behavioral of my_dc_reg_div is
 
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

-- REVISION con divisor (igual que my_hall_reg): las dos divisiones que antes
-- eran combinacionales con divisor variable (100000000/freq_pwm y luego
-- *duty/100) las hace ahora el IP div_gen_0, una detras de otra y en bucle:
--   1) frecuencia_pwm_flancos = 100000000 / freq_pwm
--   2) pwm_tope = frecuencia_pwm_flancos * duty / 100
-- El resultado es el mismo que antes (division entera, con truncado), pero
-- se refresca cada unos 80 ciclos de reloj (0,8 us) en lugar de ser un
-- divisor combinacional de 27 bits.
signal dividendo: std_logic_vector(31 downto 0);
signal divisor: std_logic_vector(31 downto 0);
signal dividendo_valid: std_logic :='0';
signal divisor_valid: std_logic :='0';
signal resultado: std_logic_vector(63 downto 0);
signal resultado_valid: std_logic :='0';
type estado_div_nombre is (DIV1_PIDE, DIV1_ESPERA, DIV2_PIDE, DIV2_ESPERA);
signal estado_div: estado_div_nombre;
-- calculo_listo='1' cuando ya se han calculado frecuencia_pwm_flancos y pwm_tope
-- (hasta entonces el PWM se queda en START, con la salida a 0)
signal calculo_listo: std_logic;
COMPONENT div_gen_0
  PORT (
    aclk : IN STD_LOGIC;
    s_axis_divisor_tvalid : IN STD_LOGIC;
    s_axis_divisor_tdata : IN STD_LOGIC_VECTOR(31 DOWNTO 0);
    s_axis_dividend_tvalid : IN STD_LOGIC;
    s_axis_dividend_tdata : IN STD_LOGIC_VECTOR(31 DOWNTO 0);
    m_axis_dout_tvalid : OUT STD_LOGIC;
    m_axis_dout_tdata : OUT STD_LOGIC_VECTOR(63 DOWNTO 0)
  );
END COMPONENT;
 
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
-- (se calcula en el proceso del divisor, mas abajo)
div_gen_0_inst : div_gen_0
  PORT MAP (
    aclk => clk,
    s_axis_divisor_tvalid => divisor_valid,
    s_axis_divisor_tdata => divisor,
    s_axis_dividend_tvalid => dividendo_valid,
    s_axis_dividend_tdata => dividendo,
    m_axis_dout_tvalid => resultado_valid,
    m_axis_dout_tdata => resultado
  );

-- pwm_tope expresa en flancos cuántos flancos debe estar la salida a 1
-- (tambien se calcula en el proceso del divisor)

-- Proceso del divisor. Cada peticion se hace con un pulso de 1 ciclo en los
-- dos valid y se espera a resultado_valid; en resultado(63 downto 32) esta el
-- cociente. Si freq_pwm vale 0 no se divide (dividir entre 0 no tiene sentido)
-- y se mantiene el ultimo valor; mientras no haya un primer calculo el PWM no
-- arranca.
process(clk, reset)
begin
if reset='1' then
    estado_div<=DIV1_PIDE;
    dividendo<="00000000000000000000000000000000";
    divisor<="00000000000000000000000000000000";
    dividendo_valid<='0';
    divisor_valid<='0';
    frecuencia_pwm_flancos<=0;
    pwm_tope<=0;
    calculo_listo<='0';
elsif clk='1' and clk'event then
    case estado_div is
    when DIV1_PIDE =>
        if freq_pwm_entero>0 then
            dividendo<=std_logic_vector(to_unsigned(100000000, 32));
            divisor<=std_logic_vector(to_unsigned(freq_pwm_entero, 32));
            dividendo_valid<='1';
            divisor_valid<='1';
            estado_div<=DIV1_ESPERA;
        end if;
    when DIV1_ESPERA =>
        dividendo_valid<='0';
        divisor_valid<='0';
        if resultado_valid='1' then
            frecuencia_pwm_flancos<=to_integer(unsigned(resultado(63 downto 32)));
            estado_div<=DIV2_PIDE;
        end if;
    when DIV2_PIDE =>
        dividendo<=std_logic_vector(resize(to_unsigned(frecuencia_pwm_flancos, 27)*to_unsigned(duty_cycle_entero, 7), 32));
        divisor<=std_logic_vector(to_unsigned(100, 32));
        dividendo_valid<='1';
        divisor_valid<='1';
        estado_div<=DIV2_ESPERA;
    when DIV2_ESPERA =>
        dividendo_valid<='0';
        divisor_valid<='0';
        if resultado_valid='1' then
            pwm_tope<=to_integer(unsigned(resultado(63 downto 32)));
            calculo_listo<='1';
            estado_div<=DIV1_PIDE;
        end if;
    when others =>
        estado_div<=DIV1_PIDE;
    end case;
end if;
end process;

process(clk, reset)
begin
if reset='1' then
	estado_pwm<=START;
elsif clk='1' and clk'event then
	case estado_pwm is
	--estado reset
	when START =>   contador_base<=0;
                	if calculo_listo='0' then
	                        estado_pwm<=START;
	                	elsif duty_cycle_entero=0 then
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