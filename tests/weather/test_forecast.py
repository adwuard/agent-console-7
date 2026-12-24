"""Offline tests. No credentials, real user location or network access required."""
import json
import sys
import tempfile
import unittest
from datetime import date, datetime, timedelta, timezone
from pathlib import Path
from unittest.mock import patch
from zoneinfo import ZoneInfo

SOURCE = Path(__file__).resolve().parents[2] / 'source/embedded/src/ces_ui/weather'
sys.path.insert(0, str(SOURCE))
import forecast as wx


def model(when):
    series = []
    for i in range(9 * 24):
        detail = dict(air_temperature=i % 24 - 5.0, relative_humidity=84,
                      wind_speed=1.5, air_pressure_at_sea_level=1012)
        span = dict(summary={'symbol_code': 'lightrain' if i == 0 else 'clearsky_day'},
                    details={'precipitation_amount': 0.1 if i == 0 else 0.0})
        series.append(dict(time=(when + timedelta(hours=i)).isoformat(),
                           data=dict(instant=dict(details=detail), next_1_hours=span)))
    return dict(timeseries=series, meta=dict(updated_at=when.isoformat()))


class WeatherTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.cache = patch.object(wx, 'CACHE', Path(tmp.name))
        self.cache.start()
        self.addCleanup(self.cache.stop)
        self.start = datetime(2026, 12, 31, 15, tzinfo=timezone.utc)
        self.zone = ZoneInfo('Asia/Shanghai')

    def test_forecast_starts_with_current_hour_and_local_tomorrow(self):
        report = wx.forecast(model(self.start), self.zone, self.start + timedelta(minutes=59))
        self.assertEqual(report['current']['time'], '2026-12-31T23:00+08:00')
        self.assertEqual(report['current']['temp_c'], -5)
        self.assertEqual(report['current']['condition'], 'rain')
        self.assertTrue(report['remaining_today']['rain'])
        self.assertEqual(len(report['hourly']), 7)
        self.assertEqual(report['hourly'][1]['time'], '2027-01-01T00:00+08:00')
        self.assertEqual(report['forecast'][0]['date'], '2027-01-01')
        self.assertEqual(report['forecast'][-1]['date'], '2027-01-07')

    def test_old_data_rejected(self):
        with self.assertRaises(ValueError):
            wx.forecast(model(self.start), self.zone, self.start + timedelta(hours=13))

    def test_history_never_includes_today_or_future(self):
        raw = (b'year,month,day,tmin,tmax\n2026,12,23,4,6\n2026,12,25,0,3\n'
               b'2026,12,28,,4\n2026,12,31,-3.1,9.9\n2027,1,1,5,12\n2027,1,2,3,9\n')
        with (SOURCE / 'stations.gz').open('rb') as index, patch.object(wx, 'get', return_value=(raw, {})):
            report = wx.history(index, 30.27, 120.16, date(2027, 1, 1))
        self.assertEqual(report['station'], '58457')
        self.assertEqual(len(report['history']), 7)
        self.assertEqual(report['history'][0]['date'], '2026-12-25')
        self.assertNotIn('high_c', report['history'][3])
        self.assertEqual(report['history'][-1], dict(date='2026-12-31', low_c=-3, high_c=10))

    def test_geolocation_privacy_and_offline_fallback(self):
        geo = dict(city='Hangzhou', latitude='30.2711', longitude='120.161',
                   timezone='Asia/Shanghai', ip='192.0.2.1')
        with patch.object(wx, 'get', return_value=(json.dumps(geo), {})):
            place, previous = wx.locate('auto')
            self.assertEqual(place[1:3], (30.27, 120.16))
            self.assertFalse(previous)
        self.assertNotIn(geo['ip'], (wx.CACHE / 'location').read_text())
        with patch.object(wx, 'get', side_effect=OSError):
            self.assertTrue(wx.locate('auto')[1])
            self.assertEqual(wx.locate('Las Vegas')[0][0], 'Las Vegas')
            wx.save('location', dict(at=0, place=place))
            with self.assertRaises(ValueError):
                wx.locate('auto')

    def test_cache_and_revalidation(self):
        data = model(self.start)
        headers = {'Expires': 'Thu, 31 Dec 2037 15:00:00 GMT', 'Last-Modified': 'test'}
        with patch.object(wx, 'get', return_value=(json.dumps(dict(properties=data)), headers)) as get:
            wx.met(30, 120)
            self.assertFalse(wx.met(30, 120)[1])
            get.assert_called_once()
        key = 'met-30.00-120.00'
        old = wx.read_cache(key)
        old['expires'] = 0
        wx.save(key, old)
        with patch.object(wx, 'get', side_effect=OSError) as get:
            self.assertTrue(wx.met(30, 120)[1])
            self.assertEqual(get.call_args.args[1], 'test')

    def test_weather_symbols(self):
        for name, code in [('rainshowersandthunder_day', 'storm'), ('clearsky_night', 'clear'),
                           ('lightssleetshowers_day', 'sleet'), ('heavysnow', 'snow'),
                           ('partlycloudy_day', 'partly_cloudy'), ('fog', 'fog'), ('new', 'unknown')]:
            self.assertEqual(wx.condition(name), code)


if __name__ == '__main__':
    unittest.main()
