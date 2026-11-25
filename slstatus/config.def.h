/* See LICENSE file for copyright and license details. */

/* interval between updates (in ms) */
const unsigned int interval = 1000;

/* text to show if no value can be retrieved */
static const char unknown_str[] = "n/a";

/* maximum command output length */
#define CMDLEN 128

/* battery levels to notify - add any levels you want to receive notification for (in percent) */
const int notifiable_levels[] = {
    20,
    10,
    5,
};
const size_t notifiable_levels_count = sizeof(notifiable_levels) / sizeof(notifiable_levels[0]);

static const char *
wifi(const char *iface)
{
	static char out[64];
	char essid[33];
	const char *p;

	if (!(p = wifi_essid(iface)))
		return "";
	snprintf(essid, sizeof(essid), "%s", p);

	if ((p = wifi_perc(iface)))
		snprintf(out, sizeof(out), "%s %s%% | ", essid, p);
	else
		snprintf(out, sizeof(out), "%s | ", essid);
	return out;
}

/*
 * function            description                     argument (example)
 *
 * battery_perc        battery percentage              battery name (BAT0)
 *                                                     NULL on OpenBSD/FreeBSD
 * battery_notify      linux battery notifications     battery name (BAT0)
 *                                                     OpenBSD/FreeBSD not supported
 * battery_remaining   battery remaining HH:MM         battery name (BAT0)
 *                                                     NULL on OpenBSD/FreeBSD
 * battery_state       battery charging state          battery name (BAT0)
 *                                                     NULL on OpenBSD/FreeBSD
 * cat                 read arbitrary file             path
 * cpu_freq            cpu frequency in MHz            NULL
 * cpu_perc            cpu usage in percent            NULL
 * datetime            date and time                   format string (%F %T)
 * disk_free           free disk space in GB           mountpoint path (/)
 * disk_perc           disk usage in percent           mountpoint path (/)
 * disk_total          total disk space in GB          mountpoint path (/)
 * disk_used           used disk space in GB           mountpoint path (/)
 * entropy             available entropy               NULL
 * gid                 GID of current user             NULL
 * hostname            hostname                        NULL
 * ipv4                IPv4 address                    interface name (eth0)
 * ipv6                IPv6 address                    interface name (eth0)
 * kernel_release      `uname -r`                      NULL
 * keyboard_indicators caps/num lock indicators        format string (c?n?)
 *                                                     see keyboard_indicators.c
 * keymap              layout (variant) of current     NULL
 *                     keymap
 * load_avg            load average                    NULL
 * netspeed_rx         receive network speed           interface name (wlan0)
 * netspeed_tx         transfer network speed          interface name (wlan0)
 * num_files           number of files in a directory  path
 *                                                     (/home/foo/Inbox/cur)
 * ram_free            free memory in GB               NULL
 * ram_perc            memory usage in percent         NULL
 * ram_total           total memory size in GB         NULL
 * ram_used            used memory in GB               NULL
 * run_command         custom shell command            command (echo foo)
 * swap_free           free swap in GB                 NULL
 * swap_perc           swap usage in percent           NULL
 * swap_total          total swap size in GB           NULL
 * swap_used           used swap in GB                 NULL
 * temp                temperature in degree celsius   sensor file
 *                                                     (/sys/class/thermal/...)
 *                                                     NULL on OpenBSD
 *                                                     thermal zone on FreeBSD
 *                                                     (tz0, tz1, etc.)
 * uid                 UID of current user             NULL
 * up                  interface is running            interface name (eth0)
 * uptime              system uptime                   NULL
 * username            username of current user        NULL
 * vol_perc            OSS/ALSA volume in percent      mixer file (/dev/mixer)
 *                                                     NULL on OpenBSD/FreeBSD
 * wifi_essid          WiFi ESSID                      interface name (wlan0)
 * wifi_perc           WiFi signal in percent          interface name (wlan0)
 */
static const struct arg args[] = {
	/* function       format         argument                                  turn signal */
	{ ram_perc,       "ram %s%% | ", NULL,                                      1,  -1 },
	{ cpu_perc,       "cpu %s%% ",   NULL,                                      1,  -1 },
	{ temp,           "%s°C | ",     "/sys/class/thermal/thermal_zone0/temp",   1,  -1 },
	{ run_command,    "bri %s | ",   "brightnessctl -m | cut -d, -f4",          0,   1 },
	{ run_command,    "vol %s ",     "wpctl get-volume @DEFAULT_AUDIO_SINK@ | awk '{ if ($3) print \"-\"; else printf \"%d%%\", $2*100 }'",                      0,   2 },
    { run_command,    "mic %s |",    "wpctl get-volume @DEFAULT_AUDIO_SOURCE@ | awk '{ printf ($3 ? \"-\" : \"^bg(72dec2)^fg(000000) on ^fg()^bg()\") }'", 0, 2 },
    { run_command,    "%s",          "bluetoothctl devices Connected | awk '/^Device / { $1 = $2 = \"\"; sub(/^ +/, \"\"); s = s ? s \",\" $0 : $0 } END { print s ? \" bt \" s \" | \" : \" \" }'", 0, 3 },
	{ wifi,           "%s",          "wlan0",                                  10,   4 },
	{ battery_state,  "bat %s",      "BAT0",                                   30,   5 },
	{ battery_perc,   "%s%% ",       "BAT0",                                   30,   5 },
	{ battery_notify, "",            "BAT0",                                   30,   5 },
	{ run_command,    "%s | ",       "read p < /sys/firmware/acpi/platform_profile; case $p in performance) echo '>';; balanced) echo =;; low-power) echo '<';; *) echo ?;; esac",        0,   6 },
	{ datetime,       "%s",          "%a %b %d %H:%M",                          1,  -1 },
};

/* maximum output string length */
#define MAXLEN CMDLEN * LEN(args)
