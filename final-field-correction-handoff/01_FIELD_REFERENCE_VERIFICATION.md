# East Sports Field reference verification

## Venue and roads

The modeled venue is **East Sports Field (东大操场)**. Tsinghua’s International Scholars’ Handbook lists it independently of Zijing Sports Field (紫荆操场). The university’s campus map labels the East field inside the sports precinct north of the University Gymnasium, with the East athletics courts to its west. Tsinghua News identifies the East field as the site of the 64th Ma Yuehan Cup opening ceremony. The early C1 capture retains the historical filename `zijing-field.png`. [International Scholars’ Handbook, chapter 9](https://www.is.tsinghua.edu.cn/International.pdf#page=89) · [University campus map, p. 2](https://iias.tsinghua.edu.cn/fj/d5jltrcap.pdf#page=2) · [Tsinghua News, April 26, 2021](https://www.tsinghua.edu.cn/info/1181/83578.htm)

Tsinghua’s road-naming notice identifies **Xinmin Road (新民路)** west of the sports precinct and **Mingde Road (明德路)** east of it. These north–south campus roads follow the long axis of the stadium. The campus map places **Zhishan Road (至善路)** along the north, short end, and shows **Tsinghua Road (清华路)** farther south. The satellite view independently shows the oval and its two long grandstands aligned north–south. Actual entrances and street setbacks are more complex than the game’s single gate. [Tsinghua road-naming notice, 2010](https://www.tsinghua.edu.cn/info/1846/73953.htm) · [Esri World Imagery](https://www.arcgis.com/home/item.html?id=10df2279f9684e4a9f6a7f08febac2a9) · [OpenStreetMap field outline](https://www.openstreetmap.org/way/32954674)

The game’s road is the **unnamed procedural campus corridor** in `Campus.h`. Xinmin Road is the closest real-world analogue for the west-side sports courts and Teaching Six context. Mingde Road is the eastern parallel counterpart. The route arrays join sites at different spacings and give both missions the field on the same side of the rider. This evidence supports the long-side alignment. A one-to-one road identity, compass bearing, gate location or scale cannot be established from the game layout.

## Saved evidence

| File | What to look for | Provenance |
|---|---|---|
| [Official campus map](visuals/reference/official-campus-map-page-2.png) | East field label, long axis and named roads | Rasterized page 2 of the [original PDF](visuals/reference/tsinghua-campus-map.pdf), Tsinghua IIAS |
| [Satellite tiles](visuals/reference/east-field-satellite.png) | Long parallel stands and north–south oval, west courts, south gymnasium | Esri World Imagery, north-up 2 × 2 mosaic, zoom 18, columns 215777–215778, rows 99237–99238. Downloaded December 27. Imagery capture date unavailable. © Esri and imagery contributors. |
| [University event panorama](visuals/reference/tsinghua-field-event.jpg) | Green playing surface, running track and spectator setting | Tsinghua News, photo credit Li Pai and Shi Jiadong, April 26, 2021 |
| [University event grandstand](visuals/reference/tsinghua-may-john-cup.jpg) | University’s field event and permanent seating | Same Tsinghua News article and photography credit |

## Model discrepancy

The accepted foundation spanned 35 units across world X and 27.6 units along Z. Its track half-extents were 16.5 and 12.8 in those axes. The road follows +Z. The corrected model keeps the same local dimensions and rotates the field by 90° so the 35-unit side and both straight sections follow Z.

| View | December 26 baseline | Candidate |
|---|---|---|
| Algebra, elevated | [Before](visuals/baseline/algebra-elevated.png) | [After](visuals/candidate/algebra-elevated.png) |
| Algebra, top-down | [Before](visuals/baseline/algebra-top.png) | [After](visuals/candidate/algebra-top.png) |
| Algebra, normal gameplay camera | [Before](visuals/baseline/algebra-ride-96.png) | [After](visuals/candidate/algebra-ride-96.png) |
| Lunch, elevated | [Before](visuals/baseline/lunch-elevated.png) | [After](visuals/candidate/lunch-elevated.png) |
| Lunch, top-down | [Before](visuals/baseline/lunch-top.png) | [After](visuals/candidate/lunch-top.png) |
| Lunch, normal gameplay camera | [Before](visuals/baseline/lunch-ride-105.png) | [After](visuals/candidate/lunch-ride-105.png) |

The baseline captures were taken before the code edit. The same native fixture generated the candidate pairs. The normal-camera fixtures put the rider at the same distance in each build. Separate production app captures show both missions in progress.
