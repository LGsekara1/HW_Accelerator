	component NewCustomIP is
		port (
			clk_clk : in std_logic := 'X'  -- clk
		);
	end component NewCustomIP;

	u0 : component NewCustomIP
		port map (
			clk_clk => CONNECTED_TO_clk_clk  -- clk.clk
		);

