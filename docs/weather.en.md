# Weather and voice

[Project home](../README.md) · [Touch and voice demo](demo.md) · **English** · [简体中文](weather.md) · [Image gallery · PDF](console-gallery.pdf)

| Open Weather Agent | Hourly rain forecast |
| --- | --- |
| ![Weather Agent on the screensaver](weather/Screensaver.png) | ![Rain in Hangzhou at 8 degrees with an hourly temperature curve](weather/rain.png) |

| Hourly | Next seven days | Previous seven days |
| --- | --- | --- |
| ![Hourly forecast for Shenzhen](weather/Hourly.png) | ![Rain in Hangzhou](weather/Forecast.png) | ![Past temperatures in Las Vegas](weather/History.png) |

The images show data at the time of the query, rendered locally in LVGL. Temperatures are in °C. Numbers along the curve correspond to each time, with daily highs above and lows below. Tap the refresh icon on the right to update the forecast. The last sync appears alongside in local time. Reduce Motion freezes the main illustration.

## Ask by voice

A recognised weather request opens the appropriate view early. A cloud agent can also call `weather.get` to open the page and retrieve the same data for the existing voice channel.

“Open weather” goes directly to the weather page. For ten seconds after recognising a weather request, or until the next utterance, the device ignores stray `ui.show_settings` calls. If that tool arrived first, the device cancels the queued gear tap or closes the panel the agent opened. Manually opened settings and push-to-talk recording stay active.

| Try asking | `period` | Result |
| --- | --- | --- |
| How warm is it? Should I bring an umbrella? | `hourly`, default | Temperature and conditions for this hour and the next six |
| Will it rain tomorrow? | `forecast` | Seven days of highs, lows and representative conditions starting tomorrow in local time |
| What was yesterday’s low? | `history` | Seven days of highs and lows through yesterday, plus station ID and distance |

- Each response includes the city, time and current hourly temperature, humidity, wind speed, sea-level pressure and forecast precipitation for one hour. `remaining_today` contains expected highs, lows and rain for the rest of today.
- Check the returned city against the request. Answer briefly in the user’s language using the returned values. For `stale` results, mention `last_sync`. If `ok` or `series_available` is false, explain that data is loading or unavailable.
- Settings, task editing, the city picker and a running oven keep priority. `page_opened` indicates whether navigation succeeded. Weather data can still be returned. The first request waits up to five seconds while fetching continues in the background.
- Use an agent that supports device MCP calls and spoken replies. During integration, compare the tool call, city, dates and spoken values. A page transition can also be triggered locally.

## Location and data sources

While online, the device prefetches in the background, checks roughly every 15 minutes and refreshes near the hour. Forecast requests respect expiry and conditional request rules. Tap the city to choose from 11 presets for the current session. Automatic location resumes after restart. The application requires no weather API key.

- [GeoJS](https://www.geojs.io/docs/v1/endpoints/geo/) estimates city and time zone from the outbound public IP. A VPN, hotspot or shared venue connection can affect accuracy. The app sends no Wi-Fi name, password or device ID. Forecast coordinates are rounded to two decimal places. The weather tool omits IP addresses and coordinates.
- [MET Norway Locationforecast](https://api.met.no/doc/locationforecast/HowTO) supplies model forecasts and trends. Samples are grouped by local date, with minimum and maximum values derived from forecast times. Daily icons prioritise precipitation. Temperatures are rounded and depend on the model interval. See [terms of service](https://api.met.no/doc/TermsOfService) and [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- [Meteostat and its data providers](https://meteostat.net/docs/data/timeseries/daily), including NOAA, DWD and Environment Canada, supply history. Daily records may include model estimates. The device selects an available station within 60 km and leaves missing values blank. The compressed station index keeps IDs and coordinates. Displayed data is filtered by date and rounded. See [Meteostat licensing](https://dev.meteostat.net/license) and [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- City and forecast data are cached in `~/.cache/ces-agent/weather/`. The app discards the public IP and labels cached results when offline. Choose a city manually if automatic location fails.

## Build and test

The ARM64 package includes Python scripts, the station index and fonts. The target needs Python 3.9 or later at `/usr/bin/python3`, system time zones and HTTPS root certificates. Network requests and history processing run in the background. The main weather graphic stops drawing when another page or the screensaver is visible.

Run `python3 -B tests/weather/test_forecast.py` from the repository root for offline checks of date boundaries, history filtering, location and caching. To rebuild the index, save the [Meteostat lite directory](https://bulk.meteostat.net/v2/stations/lite.json.gz) as `lite.json.gz` and run `python3 tools/pack_weather_stations.py lite.json.gz`. Normal builds use the bundled index.
