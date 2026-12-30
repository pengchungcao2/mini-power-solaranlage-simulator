"""Convert GeoNames cities5000.zip to map reference labels. Offline only.
https://download.geonames.org/export/dump/cities5000.zip (CC BY 4.0).
Filters populated places in Germany, orders by population, rounds positions
and normalizes common English names. Does not select a weather station.
"""
import json
import sys
from pathlib import Path
from zipfile import ZipFile

with ZipFile(sys.argv[1]) as archive:
    places = [s.split('\t') for s in archive.read('cities5000.txt').decode('utf-8').splitlines() if '\tDE\t' in s]
selected = sorted((p for p in places if p[8]=='DE' and p[7] in ('PPLC','PPLA','PPLA2','PPLA3','PPLA4','PPL')),
                  key=lambda p: (-int(p[14]), int(p[0])))
names = {'Munich':'München','Nuremberg':'Nürnberg','Cologne':'Köln','Constance':'Konstanz','Hanover':'Hannover'}
output = ['// GeoNames (CC BY 4.0), Germany. See Tools/BuildLocalPlaces.py and THIRD-PARTY.txt.']
for p in selected:
    name = json.dumps(names.get(p[1],p[1]),ensure_ascii=False)
    output.append('{%s,%d,%d},' % (name,round(float(p[4])*1e5),round(float(p[5])*1e5)))
Path(sys.argv[2]).write_text('\n'.join(output)+'\n',encoding='utf-8')
