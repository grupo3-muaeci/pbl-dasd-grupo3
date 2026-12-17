----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 19.10.2026 19:53:34
-- Design Name: 
-- Module Name: my_hall2 - Behavioral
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

entity my_hall2 is
port(
clk: in std_logic;
reset: in std_logic;
hall_verde_filtro: in std_logic;
hall_azul_filtro: in std_logic;
rpm_medio: out std_logic_vector (31 downto 0);
rpm_instant: out std_logic_vector (31 downto 0);
sentido_sal: out std_logic
);
end my_hall2;

architecture Behavioral of my_hall2 is

signal reloj_1MHz: integer range 0 to 100;

signal cont_us_hall: integer range 0 to 100_000;

type estado_nombre_hall is (START_HALL, PULSO_0_HALL, PULSO_1_HALL, SUMA_HALL, CALCULA_HALL_INST, DESPLAZA_HALL, CALC_MEDIA);
signal estado_hall: estado_nombre_hall;
signal rpm_instant_ent: integer range 0 to 200;
signal rpm_medio_ent: integer range 0 to 200;
signal rpm_0: integer range 0 to 10000;
signal rpm_1: integer range 0 to 10000;
signal rpm_2: integer range 0 to 10000;
signal rpm_3: integer range 0 to 10000;
signal rpm_4: integer range 0 to 10000;
signal rpm_5: integer range 0 to 10000;
signal rpm_6: integer range 0 to 10000;
signal rpm_7: integer range 0 to 10000;

type estado_nombre_sent is (START_SENT, SENT_0, SENT_1);
signal estado_sent: estado_nombre_sent;

begin

--automata para medir en microsegundos la duracion de una vuelta del eje primario
process(clk, reset)
begin
if reset='1' then
    reloj_1MHz<=0;
elsif rising_edge(clk) then
    if reloj_1MHz=100-1 then
        reloj_1MHz<=0;
    else
        reloj_1MHz<=reloj_1MHz+1;
    end if;
end if;
end process;      

process(clk, reset)
begin
if clk='1' and clk'event then
    if reset='1' then  
        estado_hall<=START_HALL;
        cont_us_hall<=0;
        rpm_0<=0;
        rpm_1<=0;
        rpm_2<=0;
        rpm_3<=0;
        rpm_4<=0;
        rpm_5<=0;
        rpm_6<=0;
        rpm_7<=0;
        rpm_instant_ent<=0;
        rpm_medio_ent<=0;
        rpm_instant<="00000000000000000000000000000000";
        rpm_medio<="00000000000000000000000000000000";        
    else
    if reloj_1MHz=0 then
    case estado_hall is
    when START_HALL => cont_us_hall<=4;
        estado_hall<=PULSO_0_HALL;
        rpm_instant<=std_logic_vector(to_unsigned(rpm_instant_ent, 32));
        rpm_medio<=std_logic_vector(to_unsigned(rpm_medio_ent, 32));
    when PULSO_0_HALL => cont_us_hall<=cont_us_hall+1;
            if hall_verde_filtro='1' then
                estado_hall<=PULSO_1_HALL;
            end if;
    when PULSO_1_HALL => cont_us_hall<=cont_us_hall+1;
            if hall_verde_filtro='0' then
                estado_hall<=CALCULA_HALL_INST;
            end if;
    when CALCULA_HALL_INST => cont_us_hall<=cont_us_hall;
            rpm_instant_ent<=62500/cont_us_hall;
            estado_hall<=DESPLAZA_HALL;
    when DESPLAZA_HALL => cont_us_hall<=cont_us_hall;
        rpm_instant<=std_logic_vector(to_unsigned(rpm_instant_ent, 32));
        rpm_0<=rpm_1;
        rpm_1<=rpm_2;
        rpm_2<=rpm_3;
        rpm_3<=rpm_4;
        rpm_4<=rpm_5;
        rpm_5<=rpm_6;
        rpm_6<=rpm_7;        
        rpm_7<=rpm_instant_ent;
        estado_hall<=CALC_MEDIA;        
    when CALC_MEDIA => cont_us_hall<=cont_us_hall;
        rpm_medio_ent<=(rpm_0+rpm_1+rpm_2+rpm_3+rpm_4+rpm_5+rpm_6+rpm_7)/8;
        estado_hall<=START_HALL;                      
    when others => 
        estado_hall<=START_HALL;
        cont_us_hall<=0;
        rpm_0<=0;
        rpm_1<=0;
        rpm_2<=0;
        rpm_3<=0;
        rpm_4<=0;
        rpm_5<=0;
        rpm_6<=0;
        rpm_7<=0;
        rpm_instant_ent<=0;
        rpm_medio_ent<=0;
        rpm_instant<="00000000000000000000000000000000";
        rpm_medio<="00000000000000000000000000000000";        
    end case;
    end if;
end if;
end if;
end process;    

process(clk, reset)
begin
if reset='1' then
    estado_sent<=START_SENT;
    sentido_sal<='0';
elsif rising_edge(clk) then
    case estado_sent is
    when START_SENT =>
        if hall_verde_filtro='0' and hall_azul_filtro='1' then
            estado_sent<=SENT_0;
        elsif hall_verde_filtro='1' and hall_azul_filtro='0' then
            estado_sent<=SENT_1;
        end if;    
    when SENT_0 =>
        sentido_sal<='1';
        if hall_verde_filtro='0' and hall_azul_filtro='0' then
            estado_sent<=START_SENT;
        end if;    
    when SENT_1 => 
        sentido_sal<='0';
        if hall_verde_filtro='0' and hall_azul_filtro='0' then
            estado_sent<=START_SENT;
        end if;    
    when others =>
        sentido_sal<='0';
        estado_sent<=START_SENT;
    end case;
end if;
end process;

end Behavioral;

