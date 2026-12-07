	component test is
		port (
			clk_clk : in std_logic := 'X'  -- clk
		);
	end component test;

	u0 : component test
		port map (
			clk_clk => CONNECTED_TO_clk_clk  -- clk.clk
		);

