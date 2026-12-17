----------------------------------------------------------------------------------
-- Company: 
-- Engineer: 
-- 
-- Create Date: 30.11.2026 12:27:46
-- Design Name: 
-- Module Name: my_mux_duty - Behavioral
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
use IEEE.STD_LOGIC_1164.ALL;

entity my_mux_duty is
  Port (
    modo        : in  std_logic_vector(2 downto 0);
    duty_manual : in  std_logic_vector(31 downto 0); -- "001" MANUAL
    duty_auto   : in  std_logic_vector(31 downto 0); -- "010" AUTO_MAN
    duty_out    : out std_logic_vector(31 downto 0)
  );
end my_mux_duty;

architecture Behavioral of my_mux_duty is
begin
  process(modo, duty_manual, duty_auto)
  begin
    case modo is
      when "000"  => duty_out <= (others => '0');
      when "001"  => duty_out <= duty_manual;
      when others => duty_out <= duty_auto;
    end case;
  end process;
end Behavioral;
