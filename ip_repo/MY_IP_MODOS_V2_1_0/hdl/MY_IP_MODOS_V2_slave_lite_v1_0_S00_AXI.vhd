library ieee;
use ieee.std_logic_1164.all;

use ieee.numeric_std.all;
 
entity MY_IP_MODOS_V2_slave_lite_v1_0_S00_AXI is
	generic (
		-- Users to add parameters here
 
		-- User parameters ends
		-- Do not modify the parameters beyond this line
 
		-- Width of S_AXI data bus
		C_S_AXI_DATA_WIDTH	: integer	:= 32;
		-- Width of S_AXI address bus
		C_S_AXI_ADDR_WIDTH	: integer	:= 6	-- [CAMBIO] 5 -> 6 (16 registros)
	);
	port (
		-- Users to add ports here
		sw        : in  std_logic_vector (1 downto 0);
		btn_mas   : in  std_logic;
		btn_menos : in  std_logic;
		btn_vis   : in  std_logic;
		btn_reg   : in  std_logic;
		duty      : out std_logic_vector (31 downto 0);	-- [NUEVO] puerto externo (al multiplexor)
		modo_app  : out std_logic_vector (2 downto 0);	-- [NUEVO] puerto externo (selección del multiplexor)
		-- User ports ends
		-- Do not modify the ports beyond this line
 
		S_AXI_ACLK	: in std_logic;
		S_AXI_ARESETN	: in std_logic;
		S_AXI_AWADDR	: in std_logic_vector(C_S_AXI_ADDR_WIDTH-1 downto 0);
		S_AXI_AWPROT	: in std_logic_vector(2 downto 0);
		S_AXI_AWVALID	: in std_logic;
		S_AXI_AWREADY	: out std_logic;
		S_AXI_WDATA	: in std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);
		S_AXI_WSTRB	: in std_logic_vector((C_S_AXI_DATA_WIDTH/8)-1 downto 0);
		S_AXI_WVALID	: in std_logic;
		S_AXI_WREADY	: out std_logic;
		S_AXI_BRESP	: out std_logic_vector(1 downto 0);
		S_AXI_BVALID	: out std_logic;
		S_AXI_BREADY	: in std_logic;
		S_AXI_ARADDR	: in std_logic_vector(C_S_AXI_ADDR_WIDTH-1 downto 0);
		S_AXI_ARPROT	: in std_logic_vector(2 downto 0);
		S_AXI_ARVALID	: in std_logic;
		S_AXI_ARREADY	: out std_logic;
		S_AXI_RDATA	: out std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);
		S_AXI_RRESP	: out std_logic_vector(1 downto 0);
		S_AXI_RVALID	: out std_logic;
		S_AXI_RREADY	: in std_logic
	);
end MY_IP_MODOS_V2_slave_lite_v1_0_S00_AXI;
 
architecture arch_imp of MY_IP_MODOS_V2_slave_lite_v1_0_S00_AXI is
 
	-- AXI4LITE signals
	signal axi_awaddr	: std_logic_vector(C_S_AXI_ADDR_WIDTH-1 downto 0);
	signal axi_awready	: std_logic;
	signal axi_wready	: std_logic;
	signal axi_bresp	: std_logic_vector(1 downto 0);
	signal axi_bvalid	: std_logic;
	signal axi_araddr	: std_logic_vector(C_S_AXI_ADDR_WIDTH-1 downto 0);
	signal axi_arready	: std_logic;
	signal axi_rresp	: std_logic_vector(1 downto 0);
	signal axi_rvalid	: std_logic;
 
	constant ADDR_LSB  : integer := (C_S_AXI_DATA_WIDTH/32)+ 1;
	constant OPT_MEM_ADDR_BITS : integer := 3;	-- [CAMBIO] 2 -> 3 (16 registros)
	---- Number of Slave Registers 16	-- [CAMBIO] 8 -> 16
	signal slv_reg0	:std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);
	signal slv_reg1	:std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);
	signal slv_reg2	:std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);
	signal slv_reg3	:std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);
	signal slv_reg4	:std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);
	signal slv_reg5	:std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);
	signal slv_reg6	:std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);
	signal slv_reg7	:std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);
	signal slv_reg8	:std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);	-- [NUEVO]
	signal slv_reg9	:std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);	-- [NUEVO]
	signal slv_reg10	:std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);	-- [NUEVO]
	signal slv_reg11	:std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);	-- [NUEVO]
	signal slv_reg12	:std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);	-- [NUEVO]
	signal slv_reg13	:std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);	-- [NUEVO]
	signal slv_reg14	:std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);	-- [NUEVO]
	signal slv_reg15	:std_logic_vector(C_S_AXI_DATA_WIDTH-1 downto 0);	-- [NUEVO]
	signal byte_index	: integer;
 
	signal mem_logic  : std_logic_vector(ADDR_LSB + OPT_MEM_ADDR_BITS downto ADDR_LSB);
 
	--State machine local parameters
	constant Idle : std_logic_vector(1 downto 0) := "00";
	constant Raddr: std_logic_vector(1 downto 0) := "10";
	constant Rdata: std_logic_vector(1 downto 0) := "11";
	constant Waddr: std_logic_vector(1 downto 0) := "10";
	constant Wdata: std_logic_vector(1 downto 0) := "11";
	--State machine variables
	signal state_read : std_logic_vector(1 downto 0);
	signal state_write: std_logic_vector(1 downto 0);
 
	-- Señales auxiliares para las salidas de my_modos
	signal estado_aux   : std_logic_vector (1 downto 0);
	signal opcion_aux   : std_logic_vector (2 downto 0);
	signal modo_app_aux : std_logic_vector (2 downto 0);
	signal modo_pi_aux  : std_logic_vector (2 downto 0);
	signal menu_vis_aux : std_logic_vector (2 downto 0);
	signal consigna_aux : std_logic_vector (31 downto 0);	-- [CAMBIO] 12 -> 32 bits
	signal duty_aux     : std_logic_vector (31 downto 0);	-- [NUEVO]
	signal kp_aux       : std_logic_vector (31 downto 0);	-- [NUEVO]
	signal ki_aux       : std_logic_vector (31 downto 0);	-- [NUEVO]
 
	-- Component
	component my_mod_select_2 is	-- [CAMBIO] nuevo nombre del autómata
		port (
			inicio    : in  std_logic;
			clk       : in  std_logic;
			sw        : in  std_logic_vector (1 downto 0);
			btn_mas   : in  std_logic;
			btn_menos : in  std_logic;
			btn_vis   : in  std_logic;
			btn_reg   : in  std_logic;
			estado    : out std_logic_vector (1 downto 0);
			opcion    : out std_logic_vector (2 downto 0);
			modo_app  : out std_logic_vector (2 downto 0);
			modo_pi   : out std_logic_vector (2 downto 0);
			menu_vis  : out std_logic_vector (2 downto 0);
			duty      : out std_logic_vector (31 downto 0);	-- [NUEVO]
			kp        : out std_logic_vector (31 downto 0);	-- [NUEVO]
			ki        : out std_logic_vector (31 downto 0);	-- [NUEVO]
			consigna  : out std_logic_vector (31 downto 0)	-- [CAMBIO] 12 -> 32 bits
		);
	end component;
 
begin
	-- I/O Connections assignments
 
	S_AXI_AWREADY	<= axi_awready;
	S_AXI_WREADY	<= axi_wready;
	S_AXI_BRESP	<= axi_bresp;
	S_AXI_BVALID	<= axi_bvalid;
	S_AXI_ARREADY	<= axi_arready;
	S_AXI_RRESP	<= axi_rresp;
	S_AXI_RVALID	<= axi_rvalid;
	mem_logic     <= S_AXI_AWADDR(ADDR_LSB + OPT_MEM_ADDR_BITS downto ADDR_LSB) when (S_AXI_AWVALID = '1') else axi_awaddr(ADDR_LSB + OPT_MEM_ADDR_BITS downto ADDR_LSB);
 
	-- Implement Write state machine
	process (S_AXI_ACLK)
	begin
		if rising_edge(S_AXI_ACLK) then
			if S_AXI_ARESETN = '0' then
				axi_awready <= '0';
				axi_wready <= '0';
				axi_bvalid <= '0';
				axi_bresp <= (others => '0');
				state_write <= Idle;
			else
				case (state_write) is
					when Idle =>
						if (S_AXI_ARESETN = '1') then
							axi_awready <= '1';
							axi_wready <= '1';
							state_write <= Waddr;
						else state_write <= state_write;
						end if;
					when Waddr =>
						if (S_AXI_AWVALID = '1' and axi_awready = '1') then
							axi_awaddr <= S_AXI_AWADDR;
							if (S_AXI_WVALID = '1') then
								axi_awready <= '1';
								state_write <= Waddr;
								axi_bvalid <= '1';
							else
								axi_awready <= '0';
								state_write <= Wdata;
								if (S_AXI_BREADY = '1' and axi_bvalid = '1') then
									axi_bvalid <= '0';
								end if;
							end if;
						else
							state_write <= state_write;
							if (S_AXI_BREADY = '1' and axi_bvalid = '1') then
								axi_bvalid <= '0';
							end if;
						end if;
					when Wdata =>
						if (S_AXI_WVALID = '1') then
							state_write <= Waddr;
							axi_bvalid <= '1';
							axi_awready <= '1';
						else
							state_write <= state_write;
							if (S_AXI_BREADY ='1' and axi_bvalid = '1') then
								axi_bvalid <= '0';
							end if;
						end if;
					when others =>
						axi_awready <= '0';
						axi_wready <= '0';
						axi_bvalid <= '0';
				end case;
			end if;
		end if;
	end process;
 
	process (S_AXI_ACLK)
	begin
	  if rising_edge(S_AXI_ACLK) then
	    if S_AXI_ARESETN = '0' then
	      slv_reg0 <= (others => '0');
	      slv_reg1 <= (others => '0');
	      slv_reg2 <= (others => '0');
	      slv_reg3 <= (others => '0');
	      slv_reg4 <= (others => '0');
	      slv_reg5 <= (others => '0');
	      slv_reg6 <= (others => '0');
	      slv_reg7 <= (others => '0');
	      slv_reg8 <= (others => '0');	-- [NUEVO]
	      slv_reg9 <= (others => '0');	-- [NUEVO]
	      slv_reg10 <= (others => '0');	-- [NUEVO]
	      slv_reg11 <= (others => '0');	-- [NUEVO]
	      slv_reg12 <= (others => '0');	-- [NUEVO]
	      slv_reg13 <= (others => '0');	-- [NUEVO]
	      slv_reg14 <= (others => '0');	-- [NUEVO]
	      slv_reg15 <= (others => '0');	-- [NUEVO]
	    else
	      if (S_AXI_WVALID = '1') then
	          case (mem_logic) is
	          when b"0000" =>	-- [CAMBIO] 4 bits
	            for byte_index in 0 to (C_S_AXI_DATA_WIDTH/8-1) loop
	              if ( S_AXI_WSTRB(byte_index) = '1' ) then
	                slv_reg0(byte_index*8+7 downto byte_index*8) <= S_AXI_WDATA(byte_index*8+7 downto byte_index*8);
	              end if;
	            end loop;
	          when b"0001" =>	-- [CAMBIO] 4 bits
	            for byte_index in 0 to (C_S_AXI_DATA_WIDTH/8-1) loop
	              if ( S_AXI_WSTRB(byte_index) = '1' ) then
	                slv_reg1(byte_index*8+7 downto byte_index*8) <= S_AXI_WDATA(byte_index*8+7 downto byte_index*8);
	              end if;
	            end loop;
	          when b"0010" =>	-- [CAMBIO] 4 bits
	            for byte_index in 0 to (C_S_AXI_DATA_WIDTH/8-1) loop
	              if ( S_AXI_WSTRB(byte_index) = '1' ) then
	                slv_reg2(byte_index*8+7 downto byte_index*8) <= S_AXI_WDATA(byte_index*8+7 downto byte_index*8);
	              end if;
	            end loop;
	          when b"0011" =>	-- [CAMBIO] 4 bits
	            for byte_index in 0 to (C_S_AXI_DATA_WIDTH/8-1) loop
	              if ( S_AXI_WSTRB(byte_index) = '1' ) then
	                slv_reg3(byte_index*8+7 downto byte_index*8) <= S_AXI_WDATA(byte_index*8+7 downto byte_index*8);
	              end if;
	            end loop;
	          when b"0100" =>	-- [CAMBIO] 4 bits
	            for byte_index in 0 to (C_S_AXI_DATA_WIDTH/8-1) loop
	              if ( S_AXI_WSTRB(byte_index) = '1' ) then
	                slv_reg4(byte_index*8+7 downto byte_index*8) <= S_AXI_WDATA(byte_index*8+7 downto byte_index*8);
	              end if;
	            end loop;
	          when b"0101" =>	-- [CAMBIO] 4 bits
	            for byte_index in 0 to (C_S_AXI_DATA_WIDTH/8-1) loop
	              if ( S_AXI_WSTRB(byte_index) = '1' ) then
	                slv_reg5(byte_index*8+7 downto byte_index*8) <= S_AXI_WDATA(byte_index*8+7 downto byte_index*8);
	              end if;
	            end loop;
	          when b"0110" =>	-- [CAMBIO] 4 bits
	            for byte_index in 0 to (C_S_AXI_DATA_WIDTH/8-1) loop
	              if ( S_AXI_WSTRB(byte_index) = '1' ) then
	                slv_reg6(byte_index*8+7 downto byte_index*8) <= S_AXI_WDATA(byte_index*8+7 downto byte_index*8);
	              end if;
	            end loop;
	          when b"0111" =>	-- [CAMBIO] 4 bits
	            for byte_index in 0 to (C_S_AXI_DATA_WIDTH/8-1) loop
	              if ( S_AXI_WSTRB(byte_index) = '1' ) then
	                slv_reg7(byte_index*8+7 downto byte_index*8) <= S_AXI_WDATA(byte_index*8+7 downto byte_index*8);
	              end if;
	            end loop;
	          when b"1000" =>	-- [NUEVO]
	            for byte_index in 0 to (C_S_AXI_DATA_WIDTH/8-1) loop
	              if ( S_AXI_WSTRB(byte_index) = '1' ) then
	                slv_reg8(byte_index*8+7 downto byte_index*8) <= S_AXI_WDATA(byte_index*8+7 downto byte_index*8);
	              end if;
	            end loop;
	          when b"1001" =>	-- [NUEVO]
	            for byte_index in 0 to (C_S_AXI_DATA_WIDTH/8-1) loop
	              if ( S_AXI_WSTRB(byte_index) = '1' ) then
	                slv_reg9(byte_index*8+7 downto byte_index*8) <= S_AXI_WDATA(byte_index*8+7 downto byte_index*8);
	              end if;
	            end loop;
	          when b"1010" =>	-- [NUEVO]
	            for byte_index in 0 to (C_S_AXI_DATA_WIDTH/8-1) loop
	              if ( S_AXI_WSTRB(byte_index) = '1' ) then
	                slv_reg10(byte_index*8+7 downto byte_index*8) <= S_AXI_WDATA(byte_index*8+7 downto byte_index*8);
	              end if;
	            end loop;
	          when b"1011" =>	-- [NUEVO]
	            for byte_index in 0 to (C_S_AXI_DATA_WIDTH/8-1) loop
	              if ( S_AXI_WSTRB(byte_index) = '1' ) then
	                slv_reg11(byte_index*8+7 downto byte_index*8) <= S_AXI_WDATA(byte_index*8+7 downto byte_index*8);
	              end if;
	            end loop;
	          when b"1100" =>	-- [NUEVO]
	            for byte_index in 0 to (C_S_AXI_DATA_WIDTH/8-1) loop
	              if ( S_AXI_WSTRB(byte_index) = '1' ) then
	                slv_reg12(byte_index*8+7 downto byte_index*8) <= S_AXI_WDATA(byte_index*8+7 downto byte_index*8);
	              end if;
	            end loop;
	          when b"1101" =>	-- [NUEVO]
	            for byte_index in 0 to (C_S_AXI_DATA_WIDTH/8-1) loop
	              if ( S_AXI_WSTRB(byte_index) = '1' ) then
	                slv_reg13(byte_index*8+7 downto byte_index*8) <= S_AXI_WDATA(byte_index*8+7 downto byte_index*8);
	              end if;
	            end loop;
	          when b"1110" =>	-- [NUEVO]
	            for byte_index in 0 to (C_S_AXI_DATA_WIDTH/8-1) loop
	              if ( S_AXI_WSTRB(byte_index) = '1' ) then
	                slv_reg14(byte_index*8+7 downto byte_index*8) <= S_AXI_WDATA(byte_index*8+7 downto byte_index*8);
	              end if;
	            end loop;
	          when b"1111" =>	-- [NUEVO]
	            for byte_index in 0 to (C_S_AXI_DATA_WIDTH/8-1) loop
	              if ( S_AXI_WSTRB(byte_index) = '1' ) then
	                slv_reg15(byte_index*8+7 downto byte_index*8) <= S_AXI_WDATA(byte_index*8+7 downto byte_index*8);
	              end if;
	            end loop;
	          when others =>
	            slv_reg0 <= slv_reg0;
	            slv_reg1 <= slv_reg1;
	            slv_reg2 <= slv_reg2;
	            slv_reg3 <= slv_reg3;
	            slv_reg4 <= slv_reg4;
	            slv_reg5 <= slv_reg5;
	            slv_reg6 <= slv_reg6;
	            slv_reg7 <= slv_reg7;
	            slv_reg8 <= slv_reg8;	-- [NUEVO]
	            slv_reg9 <= slv_reg9;	-- [NUEVO]
	            slv_reg10 <= slv_reg10;	-- [NUEVO]
	            slv_reg11 <= slv_reg11;	-- [NUEVO]
	            slv_reg12 <= slv_reg12;	-- [NUEVO]
	            slv_reg13 <= slv_reg13;	-- [NUEVO]
	            slv_reg14 <= slv_reg14;	-- [NUEVO]
	            slv_reg15 <= slv_reg15;	-- [NUEVO]
	        end case;
	      end if;
	    end if;
	  end if;
	end process;
 
	-- Implement read state machine
	process (S_AXI_ACLK)
	begin
		if rising_edge(S_AXI_ACLK) then
			if S_AXI_ARESETN = '0' then
				axi_arready <= '0';
				axi_rvalid <= '0';
				axi_rresp <= (others => '0');
				state_read <= Idle;
			else
				case (state_read) is
					when Idle =>
						if (S_AXI_ARESETN = '1') then
							axi_arready <= '1';
							state_read <= Raddr;
						else state_read <= state_read;
						end if;
					when Raddr =>
						if (S_AXI_ARVALID = '1' and axi_arready = '1') then
							state_read <= Rdata;
							axi_rvalid <= '1';
							axi_arready <= '0';
							axi_araddr <= S_AXI_ARADDR;
						else
							state_read <= state_read;
						end if;
					when Rdata =>
						if (axi_rvalid = '1' and S_AXI_RREADY = '1') then
							axi_rvalid <= '0';
							axi_arready <= '1';
							state_read <= Raddr;
						else
							state_read <= state_read;
						end if;
					when others =>
						axi_arready <= '0';
						axi_rvalid <= '0';
				end case;
			end if;
		end if;
	end process;
 
	-- Implement memory mapped register select and read logic generation
	-- slv_reg0: lo escribe Vitis (inicio)
	-- slv_reg1 a slv_reg9: salidas de my_mod_select_2 que lee Vitis
	-- [CAMBIO] las direcciones ahora tienen 4 bits
	S_AXI_RDATA <= slv_reg0 when (axi_araddr(ADDR_LSB+OPT_MEM_ADDR_BITS downto ADDR_LSB) = "0000" ) else
	"000000000000000000000000000000" & estado_aux   when (axi_araddr(ADDR_LSB+OPT_MEM_ADDR_BITS downto ADDR_LSB) = "0001" ) else
	"00000000000000000000000000000"  & opcion_aux   when (axi_araddr(ADDR_LSB+OPT_MEM_ADDR_BITS downto ADDR_LSB) = "0010" ) else
	"00000000000000000000000000000"  & modo_app_aux when (axi_araddr(ADDR_LSB+OPT_MEM_ADDR_BITS downto ADDR_LSB) = "0011" ) else
	"00000000000000000000000000000"  & modo_pi_aux  when (axi_araddr(ADDR_LSB+OPT_MEM_ADDR_BITS downto ADDR_LSB) = "0100" ) else
	"00000000000000000000000000000"  & menu_vis_aux when (axi_araddr(ADDR_LSB+OPT_MEM_ADDR_BITS downto ADDR_LSB) = "0101" ) else
	consigna_aux when (axi_araddr(ADDR_LSB+OPT_MEM_ADDR_BITS downto ADDR_LSB) = "0110" ) else		-- [CAMBIO] ya es de 32 bits
	duty_aux     when (axi_araddr(ADDR_LSB+OPT_MEM_ADDR_BITS downto ADDR_LSB) = "0111" ) else		-- [NUEVO] antes slv_reg7
	kp_aux       when (axi_araddr(ADDR_LSB+OPT_MEM_ADDR_BITS downto ADDR_LSB) = "1000" ) else		-- [NUEVO]
	ki_aux       when (axi_araddr(ADDR_LSB+OPT_MEM_ADDR_BITS downto ADDR_LSB) = "1001" ) else		-- [NUEVO]
	slv_reg10    when (axi_araddr(ADDR_LSB+OPT_MEM_ADDR_BITS downto ADDR_LSB) = "1010" ) else		-- [NUEVO]
	slv_reg11    when (axi_araddr(ADDR_LSB+OPT_MEM_ADDR_BITS downto ADDR_LSB) = "1011" ) else		-- [NUEVO]
	slv_reg12    when (axi_araddr(ADDR_LSB+OPT_MEM_ADDR_BITS downto ADDR_LSB) = "1100" ) else		-- [NUEVO]
	slv_reg13    when (axi_araddr(ADDR_LSB+OPT_MEM_ADDR_BITS downto ADDR_LSB) = "1101" ) else		-- [NUEVO]
	slv_reg14    when (axi_araddr(ADDR_LSB+OPT_MEM_ADDR_BITS downto ADDR_LSB) = "1110" ) else		-- [NUEVO]
	slv_reg15    when (axi_araddr(ADDR_LSB+OPT_MEM_ADDR_BITS downto ADDR_LSB) = "1111" ) else		-- [NUEVO]
	(others => '0');
 
	-- Add user logic here
	my_mod_select_2_inst : my_mod_select_2	-- [CAMBIO] nuevo nombre
	port map (
		inicio    => slv_reg0(0),
		clk       => S_AXI_ACLK,
		sw        => sw,
		btn_mas   => btn_mas,
		btn_menos => btn_menos,
		btn_vis   => btn_vis,
		btn_reg   => btn_reg,
		estado    => estado_aux,
		opcion    => opcion_aux,
		modo_app  => modo_app_aux,
		modo_pi   => modo_pi_aux,
		menu_vis  => menu_vis_aux,
		duty      => duty_aux,	-- [NUEVO]
		kp        => kp_aux,	-- [NUEVO]
		ki        => ki_aux,	-- [NUEVO]
		consigna  => consigna_aux
	);
	-- [NUEVO] Salidas externas (además de leerse por registro)
	duty     <= duty_aux;
	modo_app <= modo_app_aux;
	-- User logic ends
 
end arch_imp;
 