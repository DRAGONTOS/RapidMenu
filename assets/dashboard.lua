runner = {
	rname = "Dashboard:",
	rtheme = "-show-icons -theme ~/.config/rofi/themes/rounded-purple-dark.rasi",
	rcommand = "rofi -dmenu -p",
}

actions = {
	{
		names = "Disk",
		description = "You chose Disk.",
		command = "RapidMenu -c yourdiskconf.conf",
	},
	{
		names = "Games",
		description = "You chose Games.",
		command = "RapidMenu -c yougameconf.conf",
	},
	{
		names = "PipeWire",
		description = "You chose PipeWire",
		command = "systemctl --user restart pipestart",
	},
	{
		names = "Browser",
		description = "You chose floorp.",
		command = "floorp",
	},
}
