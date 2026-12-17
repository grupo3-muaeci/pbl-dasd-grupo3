----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 30.10.2026 12:42:44
-- Design Name: 
-- Module Name: my_distancia_div - Behavioral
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
use IEEE.std_logic_unsigned.all;

-- ESTE IP controla el sensor de ULTRASONIDOS HC_SR04
-- Tiene reloj y reset y luego varias entradas y salidas:
-- trigger: es un pulso de al menos 10 us que debe entregarse al sensor
-- echo: es el pulso que devuelve el sensor a la PYNQ Z2
-- us_echo: es una signal (en el sensor de VHDL es el output) que entrega la duración
-- que en us tiene el echo del sensor.
-- Luego este valor se pasa al ARM para que calcule la distancia en mm (us_ech/58*10)
-- o en cm (us_echo/58). Yo no hago el cálculo porque me complica el tema de los enteros y los bits
--
-- REVISION con divisor (igual que my_hall_reg): la división us_echo/58 la hace
-- el IP div_gen_0 y la distancia sale en dist_cm, en cm con formato Q16.16
-- (16 bits enteros y 16 decimales: dist_cm = cm * 65536). Por ejemplo, un echo
-- de 1160 us son 20 cm y dist_cm = 1310720. us_echo se mantiene como estaba.

entity my_hcsr04_div is
port(
clk: in std_logic; -- al ser con ARM es de 100 MHz, no de 125 MHz
reset: in std_logic;
echo: in std_logic;
trigger: out std_logic;
us_echo: out std_logic_vector (14 downto 0);
dist_cm: out std_logic_vector (31 downto 0) -- distancia en cm, Q16.16
);

end my_hcsr04_div;

architecture Behavioral of my_hcsr04_div is

signal reloj_1mhz: integer range 0 to 100;
signal cont_base_ciclo: integer range 0 to 100000000; 
type estado_nombre_hcsr04 is (INICIO, AGUANTA, DISPARO, OCHO_PULSOS, CUENTA, CALCULO, FINAL);
signal estado: estado_nombre_hcsr04;
-- declaro cont_sensor como bits para luego pasarlas sin problemas al IP y al ARM
signal cont_sensor: std_logic_vector (14 downto 0);

-- señales del divisor (mismo div_gen_0 que en MY_IP_HALL_REG: 32 bits entre 32 bits,
-- en resultado(63 downto 32) está el cociente y en (31 downto 0) el resto)
signal dividendo: std_logic_vector(31 downto 0);
signal divisor: std_logic_vector(31 downto 0);
signal dividendo_valid: std_logic :='0';
signal divisor_valid: std_logic :='0';
signal resultado: std_logic_vector(63 downto 0);
signal resultado_valid: std_logic :='0';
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

-- reducimos la frecuencia a un 1 MHz para que todo sea más evidente
process(clk, reset)
begin
if rising_edge(clk) then
    if reset='1' then
        reloj_1mhz<=0;
     else
        if reloj_1mhz=100-1 then -- 100 ciclos de 10 ns = 1 us (antes 101 ciclos, un 1 % lento)
            reloj_1mhz<=0;
        else
            reloj_1mhz<=reloj_1mhz+1;
        end if;
     end if;
end if;
end process;


-- El autómata es muy largo como es mi costumbre
-- pero así está todo separado bien
process(clk, reset)
begin
if rising_edge(clk) then
    if reset='1' then
        estado<=INICIO;
        cont_base_ciclo<=0;
        cont_sensor<="000000000000000";--0;
        us_echo<="000000000000000";
    else
    if reloj_1mhz=0 then
    case estado is
    when INICIO =>   -- comienza un nuevo ciclo de lectura, reinicio
                    estado<=AGUANTA;
                    cont_base_ciclo<=0;
                    cont_sensor<="000000000000000";
    when AGUANTA =>   -- aguanta wait 700 us antes de empezar, no es obligatorio pero lo dice Xilinx
                    cont_base_ciclo<=cont_base_ciclo+1;
                    cont_sensor<="000000000000000";
                    if cont_base_ciclo<=700 then   
                        estado<=AGUANTA;
                    else
                        estado<=DISPARO;
                    end if;
    when DISPARO =>   -- genera un trigger (pulso) de 10 us, exactos
                    -- ver el process externo para el trigger
                    cont_base_ciclo<=cont_base_ciclo+1;
                    cont_sensor<="000000000000000";
                    if cont_base_ciclo<=(10+700) then
                        estado<=DISPARO;
                    else
                        estado<=OCHO_PULSOS;
                    end if;
    when OCHO_PULSOS =>   -- wait de 200 us mientras el sensor envía 8 pulsos, ver data sheet 
                    cont_base_ciclo<=cont_base_ciclo+1;
                    cont_sensor<="000000000000000";
                    if cont_base_ciclo<=(200+10+700) then
                        estado<=OCHO_PULSOS;
                    else
                        estado<=CUENTA;
                    end if;
    when CUENTA =>   -- cada vez que echo='1' entonces suma pulsos
                    -- hay muchos rebotes, así que le he puesto que cuente
                    -- hasta alcanzar el máximo que puede durar el echo, 30 ms
                    cont_base_ciclo<=cont_base_ciclo+1;
                    if echo='1' then
                        cont_sensor<=cont_sensor+1;
                        estado<=CUENTA;
                    elsif cont_base_ciclo<(30000+200+10+700) then --quitando rebotes
                        cont_sensor<=cont_sensor;
                        estado<=CUENTA;                    
                    else
                        estado<=CALCULO;
                        cont_sensor<=cont_sensor;
                    end if;
    when CALCULO =>   -- calcular la distancia tras contar los pulsos del echo
                    -- este estado se usa fuera
                    cont_base_ciclo<=cont_base_ciclo;
                    cont_sensor<=cont_sensor;
                    us_echo<=cont_sensor;
                    estado<=FINAL;
    when FINAL =>   -- aguanta wait 30000 us (30 ms) antes de volver a leer
                    cont_base_ciclo<=cont_base_ciclo+1;
                    cont_sensor<="000000000000000";
                    if cont_base_ciclo<=(30000+30000+200+10+700) then   
                        estado<=FINAL;
                    else
                        estado<=INICIO;
                    end if;
    when others => estado<=INICIO;
                   cont_base_ciclo<=0;
                   cont_sensor<="000000000000000";--0;
    end case;
    end if;
    end if;
end if;
end process;                    

-- ATENCION. El valor de 30000 en el estado CUENTA es para contar todos los pulsos hasta el máximo
-- tiempo que puede dar el echo, que es de 4 metros. Si uno no sabe que no va pasar de 1 m, por ejemplo, pues ese valor de 30000 us
-- se puede bajar a 10000 o 5000 o lo que sea. Es interesante.

-- Cálculo de la distancia con el divisor: cm = us_echo/58, en Q16.16.
-- Este proceso va con el reloj de 100 MHz (no con el de 1 MHz) para no perder
-- el aviso resultado_valid, que dura un solo ciclo de reloj.
-- Mientras el autómata está en CALCULO (100 ciclos, cont_sensor ya tiene el
-- valor final) se pide la división de (us_echo*65536)/58. El divisor tarda
-- unos 34 ciclos en contestar, así que el resultado llega aún en CALCULO o
-- justo después. Cada resultado válido se guarda en dist_cm.
process(clk, reset)
begin
if rising_edge(clk) then
    if reset='1' then
        dividendo<="00000000000000000000000000000000";
        divisor<="00000000000000000000000000000000";
        dividendo_valid<='0';
        divisor_valid<='0';
        dist_cm<="00000000000000000000000000000000";
    else
        if estado=CALCULO then
            dividendo<='0'&cont_sensor&"0000000000000000"; -- us_echo * 65536
            divisor<=std_logic_vector(to_unsigned(58, 32));
            dividendo_valid<='1';
            divisor_valid<='1';
        else
            dividendo_valid<='0';
            divisor_valid<='0';
        end if;
        if resultado_valid='1' then
            dist_cm<=resultado(63 downto 32);
        end if;
    end if;
end if;
end process;

process(estado)
begin
case estado is
when DISPARO =>   trigger<='1';
when others =>  trigger<='0';
end case;
end process;

end Behavioral;

