"""One isolated fetch per refresh. stdin: gzip station index. stdout: JSON lines."""
import csv
import gzip
import io
import json
import math
import os
import re
import signal
import sys
import tempfile
import time
from datetime import date, datetime, timedelta, timezone
from email.utils import parsedate_to_datetime
from http.client import HTTPException
from pathlib import Path
from urllib.error import HTTPError
from urllib.request import Request, urlopen
from zoneinfo import ZoneInfo

CACHE = Path.home() / '.cache' / 'ces-agent' / 'weather'
AGENT = 'TuyaOpen-CES-Agent/1.0 https://tuyaopen.ai'
PLACES = {
    'Las Vegas': (36.17, -115.14, 'America/Los_Angeles'),
    'Los Angeles': (34.05, -118.24, 'America/Los_Angeles'),
    'New York': (40.71, -74.01, 'America/New_York'),
    'San Francisco': (37.77, -122.42, 'America/Los_Angeles'),
    'Hangzhou': (30.27, 120.16, 'Asia/Shanghai'),
    'Shenzhen': (22.54, 114.06, 'Asia/Shanghai'),
    'Shanghai': (31.23, 121.47, 'Asia/Shanghai'),
    'Beijing': (39.90, 116.41, 'Asia/Shanghai'),
    'Guangzhou': (23.13, 113.26, 'Asia/Shanghai'),
    'Tokyo': (35.68, 139.69, 'Asia/Tokyo'),
    'London': (51.51, -0.13, 'Europe/London'),
}
ERRORS = (OSError, ValueError, KeyError, IndexError, TypeError, EOFError, OverflowError, HTTPException)


def read_cache(name):
    try:
        obj = json.loads((CACHE / name).read_bytes())
        return obj if isinstance(obj, dict) else {}
    except ERRORS:
        return {}


def save(name, value):
    try:
        CACHE.mkdir(parents=True, exist_ok=True, mode=0o700)
        with tempfile.NamedTemporaryFile(dir=CACHE, delete=False) as f:
            f.write(json.dumps(value, allow_nan=False).encode())
        os.replace(f.name, CACHE / name)
    except ERRORS:
        pass  # A read-only home must not prevent live queries.


def get(url, modified=None, timeout=12):
    headers = {'User-Agent': AGENT, 'Accept-Encoding': 'gzip'}
    if modified:
        headers['If-Modified-Since'] = modified
    try:
        with urlopen(Request(url, headers=headers), timeout=timeout) as response:
            if not response.url.startswith('https://'):
                raise ValueError('redirect')
            raw = response.read(512 * 1024 + 1)
            if raw.startswith(b'\x1f\x8b'):
                raw = gzip.GzipFile(fileobj=io.BytesIO(raw)).read(512 * 1024 + 1)
            if len(raw) > 512 * 1024:
                raise ValueError('response size')
            return raw, response.headers
    except HTTPError as err:
        if err.code == 304:
            return None, err.headers
        raise


def locate(place):
    if place in PLACES:
        return (place, *PLACES[place]), False
    try:
        geo = json.loads(get('https://get.geojs.io/v1/ip/geo.json', timeout=9)[0])
        lat, lon = round(float(geo['latitude']), 2), round(float(geo['longitude']), 2)
        city = geo['city'].strip()
        if not (-90 <= lat <= 90 and -180 <= lon <= 180 and
                re.fullmatch(r"[\w .’'\-]{1,45}", city) and geo['timezone']):
            raise ValueError('location')
        ZoneInfo(geo['timezone'])
        # Neither the address itself nor any Wi-Fi identifiers go into the cache.
        loc = (city, lat, lon, geo['timezone'])
        save('location', dict(place=loc, at=time.time()))
        return loc, False
    except ERRORS:
        last = read_cache('location')
        if not 0 <= time.time() - last.get('at', 0) < 12 * 3600:
            raise ValueError('location') from None
        return last['place'], True


def met(lat, lon):
    key = f'met-{lat:.2f}-{lon:.2f}'
    old = read_cache(key)
    now = time.time()
    if now < old.get('expires', 0) and now >= old.get('at', 0):
        return old['data'], False, old['at']
    url = f'https://api.met.no/weatherapi/locationforecast/2.0/compact?lat={lat:.2f}&lon={lon:.2f}'
    try:
        raw, headers = get(url, old.get('modified'))
        data = json.loads(raw)['properties'] if raw else old['data']
        if not data['timeseries']:
            raise ValueError('no forecast')
        expires = (parsedate_to_datetime(headers['Expires']).timestamp()
                   if headers.get('Expires') else now + 900)
        save(key, dict(expires=expires, at=now, data=data,
                       modified=headers.get('Last-Modified', old.get('modified'))))
        return data, False, now
    except ERRORS:
        if not 0 <= now - old.get('at', 0) < 12 * 3600:
            raise
        return old['data'], True, old['at']


def instant(value):
    return datetime.fromisoformat(value.replace('Z', '+00:00'))


def condition(symbol):
    code = symbol.split('_')[0]
    for part, label in [('thunder', 'storm'), ('snow', 'snow'), ('sleet', 'sleet'),
                        ('rain', 'rain'), ('fog', 'fog'), ('clearsky', 'clear'),
                        ('fair', 'fair'), ('partlycloudy', 'partly_cloudy'), ('cloudy', 'cloudy')]:
        if part in code:
            return label
    return 'unknown'


def point(item, zone):
    local = instant(item['time']).astimezone(zone)
    data = item['data']
    details = data['instant']['details']
    span = data.get('next_1_hours') or data.get('next_6_hours') or {}
    symbol = span.get('summary', {}).get('symbol_code', '')
    temp = details['air_temperature']
    if not -100 <= temp <= 70:
        raise ValueError('temperature')
    return local, dict(time=local.isoformat(timespec='minutes'), temp_c=round(temp),
                       condition=condition(symbol), night=symbol.endswith(('_night', '_polartwilight')))


def forecast(data, zone, now):
    points = [point(s, zone) for s in data['timeseries']]
    # A forecast symbol describes the interval starting at its timestamp.
    idx = max(i for i, (stamp, _) in enumerate(points) if stamp <= now)
    valid, current = points[idx]
    age = (now - instant(data['meta']['updated_at'])).total_seconds()
    if (now - valid).total_seconds() >= 3600 or not -3600 <= age <= 43200:
        raise ValueError('clock or stale forecast')
    values = data['timeseries'][idx]['data']
    details = values['instant']['details']
    current = dict(current, humidity_pct=round(details['relative_humidity']),
                   wind_m_s=details['wind_speed'], pressure_hpa=round(details['air_pressure_at_sea_level']),
                   precip_next_hour_mm=values.get('next_1_hours', {}).get('details', {}).get('precipitation_amount'))
    hours = [p for _, p in points[idx:idx+7]]
    today = now.astimezone(zone).date()
    week = []
    for i in range(1, 8):
        day = today + timedelta(days=i)
        rows = [(t, p) for t, p in points if t.date() == day]
        if not rows:
            continue
        temps = [p['temp_c'] for _, p in rows]
        # Show the most significant precipitation event, otherwise the midday sky.
        ranks = {'storm': 4, 'snow': 3, 'sleet': 3, 'rain': 2, 'fog': 1}
        best = max(rows, key=lambda r: (ranks.get(r[1]['condition'], 0), -abs(r[0].hour - 12)))
        week.append(dict(date=day.isoformat(), low_c=min(temps), high_c=max(temps),
                         condition=best[1]['condition']))
    rest = [p for t, p in points[idx:] if t.date() == today]
    return dict(local_time=now.astimezone(zone).isoformat(timespec='minutes'), current=current,
                hourly=hours, forecast=week, updated=data['meta']['updated_at'],
                remaining_today=dict(low_c=min(p['temp_c'] for p in rest),
                                     high_c=max(p['temp_c'] for p in rest),
                                     rain=any(p['condition'] in ('storm', 'rain', 'sleet') for p in rest))
                if rest else None)


def nearest(stations, lat, lon):
    candidates = []
    for line in gzip.GzipFile(fileobj=stations):
        sid, y, x = line.decode().split()
        dx = ((float(x) - lon + 180) % 360 - 180) * math.cos(math.radians(lat))
        km = 111.2 * math.hypot(float(y) - lat, dx)
        # Prefer a nearby WMO station when several airports serve the same city.
        if km < 60 and re.fullmatch('[A-Z0-9]{5}', sid):
            candidates.append((km + (0 if sid.isdigit() else 8), sid, round(km)))
    return sorted(candidates)[:3]


def daily(raw, today):
    result = {}
    for row in csv.DictReader(io.StringIO(raw.decode('utf-8-sig'))):
        day = date(int(row['year']), int(row['month']), int(row['day']))
        if 1 <= (today - day).days <= 7 and row['tmin'] and row['tmax']:
            low, high = round(float(row['tmin'])), round(float(row['tmax']))
            if -100 <= low <= high <= 70:
                result[day.isoformat()] = dict(low_c=low, high_c=high)
    return result


def history(stations, lat, lon, today):
    days = [(today - timedelta(days=i)).isoformat() for i in range(7, 0, -1)]
    best = {}
    for _, sid, km in nearest(stations, lat, lon):
        key = f'history-{sid}'
        cache = read_cache(key)
        records = cache.get('days', {}) if cache.get('date') == str(today) else {}
        if not records:
            for year in sorted({d[:4] for d in days}, reverse=True):
                try:
                    raw, _ = get(f'https://data.meteostat.net/daily/{year}/{sid}.csv.gz', timeout=8)
                    records.update(daily(raw, today))
                except ERRORS:
                    continue
            if records:
                save(key, dict(date=str(today), days=records))
            else:
                # Preserve the overlapping part of yesterday's window when offline.
                records = {d: r for d, r in cache.get('days', {}).items() if d in days}
        if len(records) > len(best):
            best, station, distance = records, sid, km
        if len(best) == 7:
            break
    if not best:
        return {}
    return dict(station=station, distance_km=distance,
                history=[dict(date=d, **best.get(d, {})) for d in days])


def send(obj):
    print(json.dumps(obj, separators=(',', ':'), allow_nan=False), flush=True)


def main(place):
    signal.alarm(32)
    try:
        (city, lat, lon, timezone_id), previous = locate(place)
        zone = ZoneInfo(timezone_id)
    except ERRORS:
        send({'error': 'location'})
        return
    try:
        data, cached, received = met(lat, lon)
        now = datetime.now(timezone.utc)
        report = forecast(data, zone, now)
        report.update(city=city, source='MET Norway', location='last_ip' if previous else
                      ('ip' if place == 'auto' else 'manual'), stale=previous or cached,
                      last_sync=datetime.fromtimestamp(received, zone).isoformat(timespec='minutes'),
                      fetched=int(time.time()))
        send(report)  # Do not hold the current conditions for the archive request.
    except ERRORS:
        send({'error': 'forecast', 'city': city})
        return
    past = history(sys.stdin.buffer, lat, lon, now.astimezone(zone).date())
    if past:
        send(dict(report, **past, history_source='Meteostat and its data providers'))


if __name__ == '__main__':
    main(sys.argv[1])
