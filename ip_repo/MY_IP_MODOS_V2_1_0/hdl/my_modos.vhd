library IEEE;
use IEEE.STD_LOGIC_1164.ALL;
use IEEE.NUMERIC_STD.ALL;
use IEEE.std_logic_unsigned.all;


-- =============================================================
-- Autómata de modos del ventilador
--   sw = 00 -> CONF_APP
--   sw = 11 -> EJECUCION
--   sw = 10 -> CONF_PI
--   sw = 01 -> LIBRE
-- Los botones llegan ya filtrados y cada uno actúa al soltarlo.
-- =============================================================


entity my_mod_select_2 is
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
        duty : out std_logic_vector (31 downto 0);
        kp : out std_logic_vector (31 downto 0);
        ki : out std_logic_vector (31 downto 0);
        consigna  : out std_logic_vector (31 downto 0)
    );
end my_mod_select_2;


architecture Behavioral of my_mod_select_2 is


    type estado_modos_nombre is (CONF_APP, EJECUCION, CONF_PI, LIBRE);
    signal estado_modos : estado_modos_nombre;
    signal estado_anterior : estado_modos_nombre;


    -- Botones registrados a la entrada (corta el retardo de ruteo desde MY_IP_FILTRO_4)
    signal mas_reg        : std_logic;
    signal menos_reg      : std_logic;
    signal vis_reg        : std_logic;
    signal reg_reg        : std_logic;

    -- Valor anterior de cada botón
    signal mas_anterior   : std_logic;
    signal menos_anterior : std_logic;
    signal vis_anterior   : std_logic;
    signal reg_anterior   : std_logic;


    -- Vale 1 justo cuando se suelta el botón
    signal suelta_mas   : std_logic;
    signal suelta_menos : std_logic;
    signal suelta_vis   : std_logic;
    signal suelta_reg   : std_logic;

    -- Autorrepetición al mantener pulsado + o - (reloj de 100 MHz)
    constant CICLOS_ESPERA_REP : integer := 40000000; -- 0,4 s antes de empezar a repetir
    constant CICLOS_PASO_REP   : integer := 10000000; -- 0,1 s entre pasos (10 pasos/s)
    signal cont_rep_mas     : integer range 0 to CICLOS_ESPERA_REP;
    signal cont_rep_menos   : integer range 0 to CICLOS_ESPERA_REP;
    signal repitiendo_mas   : std_logic;
    signal repitiendo_menos : std_logic;
    signal pulso_mas        : std_logic;
    signal pulso_menos      : std_logic;


    -- Señales auxiliares de las salidas
    signal opcion_app_aux : std_logic_vector (2 downto 0);
    signal opcion_pi_aux  : std_logic_vector (2 downto 0);
    signal opcion_app_select_aux  : std_logic_vector (2 downto 0);
    signal opcion_pi_select_aux  : std_logic_vector (2 downto 0);
    signal modo_app_aux   : std_logic_vector (2 downto 0);
    signal modo_pi_aux    : std_logic_vector (2 downto 0);
    signal menu_vis_aux   : std_logic_vector (2 downto 0);
    signal consigna_aux   : integer range 0 to 3000;
    signal duty_aux       : integer range 0 to 100;
    signal kp_aux         : integer range 0 to 50;
    signal ki_aux         : integer range 0 to 100;




begin


    -- ---------------------------------------------------------
    -- 1. Registramos las entradas y guardamos el valor anterior de cada botón
    -- ---------------------------------------------------------
    process(inicio, clk)
    begin
        if inicio = '1' then
            mas_reg        <= '0';
            menos_reg      <= '0';
            vis_reg        <= '0';
            reg_reg        <= '0';
            mas_anterior   <= '0';
            menos_anterior <= '0';
            vis_anterior   <= '0';
            reg_anterior   <= '0';
        elsif rising_edge(clk) then
            mas_reg        <= btn_mas;
            menos_reg      <= btn_menos;
            vis_reg        <= btn_vis;
            reg_reg        <= btn_reg;
            mas_anterior   <= mas_reg;
            menos_anterior <= menos_reg;
            vis_anterior   <= vis_reg;
            reg_anterior   <= reg_reg;
        end if;
    end process;


    -- Botón soltado: antes valía 1 y ahora vale 0
    suelta_mas   <= mas_anterior   and not mas_reg;
    suelta_menos <= menos_anterior and not menos_reg;
    suelta_vis   <= vis_anterior   and not vis_reg;
    suelta_reg   <= reg_anterior   and not reg_reg;


    -- ---------------------------------------------------------
    -- 1 B. Autorrepetición de + y - al mantener pulsado (salidas registradas)
    --      Toque corto: actúa al soltar (como antes).
    --      Pulsación larga: repite cada 0,1 s y al soltar NO da un paso extra.
    --      Si se pulsan los dos a la vez, no repite ninguno.
    -- ---------------------------------------------------------
    process(inicio, clk)
    begin
        if inicio = '1' then
            cont_rep_mas     <= 0;
            cont_rep_menos   <= 0;
            repitiendo_mas   <= '0';
            repitiendo_menos <= '0';
            pulso_mas        <= '0';
            pulso_menos      <= '0';
        elsif rising_edge(clk) then
            pulso_mas   <= '0';
            pulso_menos <= '0';

            -- Botón +
            if mas_reg = '1' and menos_reg = '0' then
                if repitiendo_mas = '0' then
                    if cont_rep_mas = CICLOS_ESPERA_REP then
                        repitiendo_mas <= '1';
                        cont_rep_mas   <= 0;
                        pulso_mas      <= '1';
                    else
                        cont_rep_mas <= cont_rep_mas + 1;
                    end if;
                else
                    if cont_rep_mas = CICLOS_PASO_REP then
                        cont_rep_mas <= 0;
                        pulso_mas    <= '1';
                    else
                        cont_rep_mas <= cont_rep_mas + 1;
                    end if;
                end if;
            else
                if suelta_mas = '1' and repitiendo_mas = '0' then
                    pulso_mas <= '1';
                end if;
                cont_rep_mas   <= 0;
                repitiendo_mas <= '0';
            end if;

            -- Botón -
            if menos_reg = '1' and mas_reg = '0' then
                if repitiendo_menos = '0' then
                    if cont_rep_menos = CICLOS_ESPERA_REP then
                        repitiendo_menos <= '1';
                        cont_rep_menos   <= 0;
                        pulso_menos      <= '1';
                    else
                        cont_rep_menos <= cont_rep_menos + 1;
                    end if;
                else
                    if cont_rep_menos = CICLOS_PASO_REP then
                        cont_rep_menos <= 0;
                        pulso_menos    <= '1';
                    else
                        cont_rep_menos <= cont_rep_menos + 1;
                    end if;
                end if;
            else
                if suelta_menos = '1' and repitiendo_menos = '0' then
                    pulso_menos <= '1';
                end if;
                cont_rep_menos   <= 0;
                repitiendo_menos <= '0';
            end if;
        end if;
    end process;


    -- ---------------------------------------------------------
    -- 2. Autómata: los switches eligen el estado
    -- ---------------------------------------------------------
    process(inicio, clk)
    begin
        if inicio = '1' then
            estado_modos <= CONF_APP;
        elsif rising_edge(clk) then
            case estado_modos is


                when CONF_APP =>
                    if sw = "11" then
                        estado_modos <= EJECUCION;
                    elsif sw = "10" then
                        estado_modos <= CONF_PI;
                    elsif sw = "01" then
                        estado_modos <= LIBRE;
                    end if;


                when EJECUCION =>
                    if sw = "00" then
                        estado_modos <= CONF_APP;
                    elsif sw = "10" then
                        estado_modos <= CONF_PI;
                    elsif sw = "01" then
                        estado_modos <= LIBRE;
                    end if;


                when CONF_PI =>
                    if sw = "00" then
                        estado_modos <= CONF_APP;
                    elsif sw = "11" then
                        estado_modos <= EJECUCION;
                    elsif sw = "01" then
                        estado_modos <= LIBRE;
                    end if;


                when LIBRE =>
                    if sw = "00" then
                        estado_modos <= CONF_APP;
                    elsif sw = "11" then
                        estado_modos <= EJECUCION;
                    elsif sw = "10" then
                        estado_modos <= CONF_PI;
                    end if;


                when others =>
                    estado_modos <= CONF_APP;


            end case;
        end if;
    end process;


    -- ---------------------------------------------------------
    -- 3. Salida del estado
    -- ---------------------------------------------------------
    process(estado_modos)
    begin
        case estado_modos is
            when CONF_APP  => estado <= "00";
            when EJECUCION => estado <= "11";
            when CONF_PI   => estado <= "10";
            when LIBRE     => estado <= "01";
            when others    => estado <= "00";
        end case;
    end process;


    -- ---------------------------------------------------------
    -- 4. CONF_APP: + y - cambian la opción (0 a 5)
    --    REG la guarda en modo_app
    --    0 Stop, 1 Manual, 2 A1, 3 A2, 4 A3, 5 A4
    --
    --    CONF_APP en menu_vis_aux = 001: REG guarda y cambia la opcion (0 a 1)
    --    0 Duty, 1 consigna 
    --    opcion_app_select_aux es de 3 bits mas valores a cambiar disponibles
    -- ---------------------------------------------------------
    process(inicio, clk)
    begin
        if inicio = '1' then
            opcion_app_aux <= "000";
            opcion_app_select_aux <= "000";
            modo_app_aux   <= "000";
        elsif rising_edge(clk) then
            -- Reset del selector de parametros se puede quitar si no se necesita
            if not(estado_modos = CONF_APP and menu_vis_aux = 1) then
                opcion_app_select_aux <= "000";
            end if;
            
            if estado_modos = CONF_APP and menu_vis_aux = 0 then
                if suelta_mas = '1' then
                    if opcion_app_aux = 5 then
                        opcion_app_aux <= "000";
                    else
                        opcion_app_aux <= opcion_app_aux + 1;
                    end if;
                elsif suelta_menos = '1' then
                    if opcion_app_aux = 0 then
                        opcion_app_aux <= "101";
                    else
                        opcion_app_aux <= opcion_app_aux - 1;
                    end if;
                elsif suelta_reg = '1' then
                    modo_app_aux <= opcion_app_aux;
                end if;
            elsif estado_modos = CONF_APP and menu_vis_aux = 1 then
                if suelta_reg = '1' then
                    if opcion_app_select_aux = 1 then
                        opcion_app_select_aux <= "000";
                    else    
                        opcion_app_select_aux <= opcion_app_select_aux + 1;
                    end if;
                 end if;
            end if;
        end if;
    end process;


    -- ---------------------------------------------------------
    -- 5. CONF_PI: + y - cambian la opción (0 a 5)
    --    REG la guarda en modo_pi
    --    0 PI1, 1 PI2, 2 PI3, 3 PI4, 4 PI5, 5 PI6
    --
    --    CONF_PI en menu_vis_aux = 001: REG guarda y cambia la opcion (0 a 1)
    --    0 Kp, 1 Ki 
    --    opcion_pi_select_aux es de 3 bits mas valores a cambiar disponibles
    -- ---------------------------------------------------------
    process(inicio, clk)
    begin
        if inicio = '1' then
            opcion_pi_aux <= "000";
            opcion_pi_select_aux <= "000";
            modo_pi_aux   <= "000";
        elsif rising_edge(clk) then
        
            -- Reset del selector de parametros se puede quitar si no se necesita
            if not(estado_modos = CONF_PI and menu_vis_aux = 1) then
                opcion_pi_select_aux <= "000";
            end if;
        
            if estado_modos = CONF_PI and menu_vis_aux = 0 then
                if suelta_mas = '1' then
                    if opcion_pi_aux = 5 then
                        opcion_pi_aux <= "000";
                    else
                        opcion_pi_aux <= opcion_pi_aux + 1;
                    end if;
                elsif suelta_menos = '1' then
                    if opcion_pi_aux = 0 then
                        opcion_pi_aux <= "101";
                    else
                        opcion_pi_aux <= opcion_pi_aux - 1;
                    end if;
                elsif suelta_reg = '1' then
                    modo_pi_aux <= opcion_pi_aux;
                end if;
            elsif estado_modos = CONF_PI and menu_vis_aux = 1 then
                if suelta_reg = '1' then
                    if opcion_pi_select_aux = 1 then
                        opcion_pi_select_aux <= "000";
                    else    
                        opcion_pi_select_aux <= opcion_pi_select_aux + 1;
                    end if;
                 end if;
            end if;
        end if;
    end process;


    -- ---------------------------------------------------------
    -- 6. EJECUCION: + y - suben o bajan la consigna
    --    de 25 en 25 (1 rpm por paso con ESCALA_CONSIGNA = 25), entre 0 y 3000
    -- ---------------------------------------------------------
    process(inicio, clk)
    begin
        if inicio = '1' then
            consigna_aux <= 0;
        elsif rising_edge(clk) then
            if estado_modos = EJECUCION and modo_app_aux = "010" then
                if pulso_mas = '1' then
                    if consigna_aux < 3000 then
                        consigna_aux <= consigna_aux + 25;
                    end if;
                elsif pulso_menos = '1' then
                    if consigna_aux > 0 then
                        consigna_aux <= consigna_aux - 25;
                    end if;
                end if;
            elsif estado_modos = CONF_APP and menu_vis_aux = "001" and opcion_app_select_aux = "001" then
                if pulso_mas = '1' then
                    if consigna_aux < 3000 then
                        consigna_aux <= consigna_aux + 25;
                    end if;
                elsif pulso_menos = '1' then
                    if consigna_aux > 0 then
                        consigna_aux <= consigna_aux - 25;
                    end if;
                end if;
            end if;
        end if;
    end process;




    ------------------------------------------------------------
    -- 6 B. EJECUCION: + y - suben o bajan el duty
    -- el duty de 10 en 10, entre 0 y 100%
    -- ---------------------------------------------------------
    process(inicio, clk)
    begin
        if inicio= '1' then
            duty_aux <= 0;
        elsif rising_edge(clk) then
            if estado_modos = EJECUCION and modo_app_aux = "001" then
                if pulso_mas = '1' then
                    if duty_aux < 100 then
                        duty_aux <= duty_aux + 10;
                    end if;
                elsif pulso_menos = '1' then
                    if duty_aux > 0 then
                        duty_aux <= duty_aux - 10;
                    end if;
                end if;
            elsif estado_modos = CONF_APP and menu_vis_aux = "001" and opcion_app_select_aux = "000" then
                if pulso_mas = '1' then
                    if duty_aux < 100 then
                        duty_aux <= duty_aux + 10;
                    end if;
                elsif pulso_menos = '1' then
                    if duty_aux > 0 then
                        duty_aux <= duty_aux - 10;
                    end if;
                end if;
            end if;
        end if;
    end process;




    ------------------------------------------------------------
    --     6 C. Lo de los registros del Kp y Ki
    --     
    --  Kp 0-5 con pasos de 0.1 (arranca en 16 -> 1,6)
    --  se hace 0-50 en Vitis dividir entre 10
    --
    --  Ki 0-100 con pasos de 1 (arranca en 35)
    -- ---------------------------------------------------------
    process(inicio, clk)
    begin
    if inicio= '1' then
      kp_aux <= 16;
      ki_aux <= 35;
    elsif rising_edge(clk) then
        if estado_modos = CONF_PI and menu_vis_aux = "001" and opcion_pi_select_aux = "000" then
            if pulso_mas = '1' then
                if kp_aux < 50 then
                    kp_aux <= kp_aux + 1;
                end if;
            elsif pulso_menos = '1' then
                if kp_aux > 0 then
                    kp_aux <= kp_aux - 1;
                end if;
            end if;
        elsif estado_modos = CONF_PI and menu_vis_aux = "001" and opcion_pi_select_aux = "001" then
            if pulso_mas = '1' then
                if ki_aux < 100 then
                    ki_aux <= ki_aux + 1;
                end if;
            elsif pulso_menos = '1' then
                if ki_aux > 0 then
                    ki_aux <= ki_aux - 1;
                end if;
            end if;
        end if;
    end if;


    end process;


    -- ---------------------------------------------------------
    -- 7. VIS:
    --    En MODO EJECUCION cambia el menú del OLED (0 a 4)
    --    0 Configuración, 1 Valores, 2 Parámetros PI,
    --    3 Gráficas, 4 Otros
    --    
    --    En MODO CONF_APP cambia el menu del OLED (0 a 1)
    --    0 Configuracion Mode
    --    1 Parametros Duty RPM
    --
    --    En MODO CONF_PI cambia el menu del OLED (0 a 1)
    --    0 Configuracion PI
    --    1 Parametros KP KI
    -- ---------------------------------------------------------
    process(inicio, clk)
    begin
        if inicio = '1' then
            menu_vis_aux <= "000";
            estado_anterior <= CONF_APP;
        elsif rising_edge(clk) then
            estado_anterior <= estado_modos;
            if estado_modos /= estado_anterior then
                menu_vis_aux <= "000";
            elsif suelta_vis = '1' and estado_modos=EJECUCION then
                if menu_vis_aux = 4 then
                    menu_vis_aux <= "000";
                else
                    menu_vis_aux <= menu_vis_aux + 1;
                end if;
            elsif suelta_vis ='1' and estado_modos=CONF_APP then
                if menu_vis_aux = 1 then
                    menu_vis_aux <= "000";
                else
                    menu_vis_aux <= menu_vis_aux + 1;
                end if;
            elsif suelta_vis ='1' and estado_modos=CONF_PI then
                if menu_vis_aux = 1 then
                    menu_vis_aux <= "000";
                else
                    menu_vis_aux <= menu_vis_aux + 1;
                end if;
            end if;
        end if;
    end process;


    -- ---------------------------------------------------------
    -- 8. Opción que se está mirando:
    --    la del PI en CONF_PI o el selector de KP KI 
    --    la de la app en CONF_APP o el selector de duty consigna
    -- ---------------------------------------------------------
    process(estado_modos, opcion_app_aux, opcion_pi_aux, opcion_app_select_aux, opcion_pi_select_aux, menu_vis_aux)
    begin
        case estado_modos is
            when CONF_PI =>
                if menu_vis_aux = "001" then
                    opcion <= opcion_pi_select_aux; -- 0 = Kp, 1 = Ki
                else
                    opcion <= opcion_pi_aux;
                end if;
            when CONF_APP =>
                if menu_vis_aux = "001" then
                    opcion <= opcion_app_select_aux; -- 0 = Duty, 1 = Consigna
                else
                    opcion <= opcion_app_aux;
                end if;
            when others  => opcion <= opcion_app_aux;
        end case;
    end process;


    -- ---------------------------------------------------------
    -- 9. Salidas
    -- ---------------------------------------------------------
    modo_app <= modo_app_aux;
    modo_pi  <= modo_pi_aux;
    menu_vis <= menu_vis_aux;
    consigna <= std_logic_vector(to_unsigned(consigna_aux, 32));
    duty     <= std_logic_vector(to_unsigned(duty_aux, 32));
    kp       <= std_logic_vector(to_unsigned(kp_aux, 32));
    ki       <= std_logic_vector(to_unsigned(ki_aux, 32));
    
end Behavioral;
