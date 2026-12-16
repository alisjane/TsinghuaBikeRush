"""Package scripted Raylib captures as offline review pages on macOS."""

import base64
import html
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory


ROOT = Path(__file__).resolve().parents[3]
EVIDENCE = ROOT / "build/m4-evidence"
RECORDINGS = EVIDENCE / "recordings"
LABELS = {
    "baseline": "Baseline posture", "current": "Current production",
    "A": "A · Compact pebble", "B": "B · Plump oval",
    "C": "C · Round miniature", "B-longer": "B · Longer cycle",
}
ANGLES = ["front", "side", "three-quarter", "overhead", "gameplay"]
LESSONS = [
    "Ride your bike", "Take a break", "Beat the clock", "Keep your hearts",
    "Read the riders", "Read the traffic", "Earn your score", "Master the junctions",
]

STYLE = """
:root { color-scheme:light; --ink:#302749; --violet:#60499a; --paper:#fff9ec; --line:#dbd1eb; }
* { box-sizing:border-box }
body { margin:0; color:var(--ink); background:#e8ecf9; font:16px/1.5 system-ui,sans-serif }
main { max-width:1320px; margin:auto; padding:2rem clamp(1rem,4vw,3rem) 4rem }
h1 { font-size:clamp(2rem,5.5vw,4rem); line-height:1; margin:.4rem 0 1rem; letter-spacing:-.055em }
h2 { margin:.4rem 0 .8rem; font-size:1.65rem; letter-spacing:-.025em }
p { max-width:74ch; margin:.6rem 0 1rem }
nav { display:flex; flex-wrap:wrap; gap:.55rem; margin:1.2rem 0 }
button,select { border:1px solid var(--line); background:var(--paper); color:inherit; font:inherit;
  border-radius:999px; padding:.5rem .9rem; cursor:pointer }
button[aria-current] { background:#ffde93; border-color:#b98f42 }
button:focus-visible,select:focus-visible,a:focus-visible { outline:3px solid var(--violet); outline-offset:3px }
section { padding:clamp(.8rem,2.3vw,1.7rem); border:1px solid var(--line);
  border-radius:1.2rem; background:var(--paper) }
label { display:inline-flex; align-items:center; gap:.55rem; margin:0 .9rem .85rem 0 }
.gallery { display:grid; grid-template-columns:repeat(auto-fit,minmax(min(100%,330px),1fr)); gap:1rem }
figure { margin:0; padding:.55rem; border:1px solid var(--line); border-radius:.75rem; background:white }
figure img { width:100%; aspect-ratio:16/9; object-fit:contain; background:#e9ecf7; border-radius:.4rem; display:block }
figcaption { padding:.35rem .15rem .1rem; font-weight:590 }
a { color:var(--violet) }
footer { padding-top:1rem }
@media print { body,section { background:white } nav,footer { display:none }
 main { padding:0 } section { border:0 } figure { break-inside:avoid } }
"""


def screen(run, name):
    return f"{run}/screens/{name}.png"


def pair(label, key):
    return [label, key]


def static_view(labels, run):
    return {"Options": {}, "Frames": {"": [pair(label, screen(run, key)) for label, key in labels]}}


def recording(label, run, prefix, interval, stride=1):
    output = RECORDINGS / f"{prefix.removesuffix('-')}.gif"
    frames = sorted((EVIDENCE / run / "clips").glob(f"{prefix}*.png"))[::stride]
    if len(frames) < 2:
        raise ValueError(f"Missing motion evidence for {label}")
    subprocess.run(
        [str(RECORDINGS / "encode"), str(output), str(interval * stride), *map(str, frames)],
        check=True,
    )
    return pair(label, str(output.relative_to(EVIDENCE)))


def group(options, frames):
    return {"Options": options, "Frames": frames}


def data_groups():
    titles = ["Start Game", "How to Play", "Records", "Exit"]
    title = group({"Selection": titles}, {
        name: [
            pair("A · Second Gate", screen("final-milestone-4", f"title-A-{i}")),
            pair("B · Great Auditorium and sundial", screen("final-milestone-4", f"title-B-{i}")),
        ] for i, name in enumerate(titles, 1)
    })
    geometry = group({"Vehicle": ["Bicycle", "Delivery e-bike"], "View": ANGLES}, {
        f"{vehicle}|{angle}": [
            pair(label, screen("final-milestone-4", f"cyclist-{model}-{bike}-{angle}"))
            for model, label in LABELS.items()
        ] for vehicle, bike in zip(["Bicycle", "Delivery e-bike"], ["bike", "ebike"])
        for angle in ANGLES
    })
    world = group({"Location": ["Teaching Six", "Zijing Canteen"],
                   "View": ["approach", "oblique", "overhead", "front", "postcard"]}, {
        **{f"Teaching Six|{angle}": [
            pair("Baseline Teaching Six", screen("final-milestone-4", f"teaching-baseline-{angle}")),
            pair("Courtyard candidate", screen("final-milestone-4", f"teaching-courtyard-{angle}")),
        ] for angle in ["approach", "oblique", "overhead", "front", "postcard"]},
        **{"Zijing Canteen|" + angle: [
            pair("Baseline district", screen("final-milestone-4", f"canteen-baseline-{view}")),
            pair("Denser district", screen("final-milestone-4", f"canteen-dense-{view}")),
        ] for angle, view in [("approach", "approach"), ("oblique", "district")]},
        "Zijing Canteen|postcard": [
            pair("Lunch arrival postcard", screen("final-rides", "UI-09-lunch-postcard")),
        ],
    })
    handbook = group({"Lesson": LESSONS}, {
        name: [
            pair("Lesson spread", screen("final-handbook", f"handbook-{i}")),
            recording("Automatic loop", "final-handbook", f"handbook-{i}-", 1 / 12, 2),
            *[
                pair(label, screen("final-handbook", f"handbook-{i}-example-{role}"))
                for role, label in enumerate(
                    ["Delivery", "Speed", "Late", "Distracted", "Leisure", "Social"] if i == 5 else
                    ["Controller", "Walkers", "Car", "Shuttle"] if i == 6 else [], 1
                )
            ],
        ] for i, name in enumerate(LESSONS, 1)
    })
    screens = [
        pair(label, screen(run, name))
        for label, run, name in [
            ("Live title", "final-menus", "UI-01-title"),
            ("Title hover", "final-menus", "UI-01-hover"),
            ("Title press", "final-menus", "UI-01-pressed"),
            ("Algebra selector", "final-menus", "UI-02-algebra"),
            ("Lunch locked", "final-menus", "UI-02-lunch-locked"),
            ("Lunch unlocked", "final-unlocked", "UI-02-lunch-unlocked"),
            ("Algebra briefing", "final-menus", "UI-03-algebra"),
            ("Lunch briefing", "final-unlocked", "UI-03-lunch"),
            ("Algebra pause", "final-menus", "UI-06-algebra-pause"),
            ("Lunch pause", "final-unlocked", "UI-06-lunch-pause"),
            ("Countdown", "final-menus", "UI-08-countdown"),
            ("Retry countdown", "final-menus", "UI-06-retry-countdown"),
            ("Records", "final-unlocked", "UI-05-records"),
            ("Reset confirmation", "final-unlocked", "UI-05-reset"),
            ("Handbook at 800 × 500", "final-menus", "UI-04-small-window"),
            ("Algebra charging HUD", "final-mechanics", "UI-07-algebra-charge"),
            ("Lunch braking HUD", "final-mechanics", "UI-07-lunch-brake"),
        ]
    ]
    endings = [
        pair(label, screen(run, name))
        for label, run, name in [
            ("Algebra postcard", "final-rides", "UI-09-algebra-postcard"),
            ("Lunch postcard", "final-rides", "UI-09-lunch-postcard"),
            ("Algebra success", "final-rides", "UI-10-algebra-success"),
            ("Lunch success", "final-rides", "UI-10-lunch-success"),
            ("Algebra third hit", "final-scenes", "S09a-algebra-third-hit"),
            ("Lunch third hit", "final-scenes", "S09a-lunch-third-hit"),
            ("Algebra timeout", "final-scenes", "S09b-algebra-timeout"),
            ("Lunch timeout", "final-scenes", "S09b-lunch-timeout"),
            ("Fatal car collision", "final-scenes", "S09c-car"),
            ("Fatal shuttle collision", "final-scenes", "S09c-shuttle"),
            ("Lunch unlock", "final-rides", "UI-11-unlock"),
        ]
    ]
    movement = {
        "Unlock and cycling": [
            recording("Lunch unlock swarm", "final-rides", "UI-11-unlock-", 4 / 60),
            recording("Side · slow motion", "final-milestone-4", "pedal-side-", .1),
            recording("Three-quarter · slow motion", "final-milestone-4", "pedal-three-quarter-", .1),
            recording("Steer, charge and brake · gameplay camera",
                      "final-milestone-4", "gameplay-pedal-", 3 / 60),
        ],
        "Routes and arrivals": [
            recording("Algebra full route", "final-rides", "algebra-route-", .5, 2),
            recording("Lunch full route", "final-rides", "lunch-route-", .5, 2),
            recording("Algebra park and postcard", "final-rides", "UI-09-algebra-", 8 / 60),
            recording("Lunch park and postcard", "final-rides", "UI-09-lunch-", 8 / 60),
        ],
        "Impacts and rescue": [
            recording("Algebra ordinary collision", "final-scenes", "algebra-hit1-", 8 / 60),
            recording("Lunch final collision", "final-scenes", "lunch-hit3-", 8 / 60),
            recording("Algebra motor recovery", "final-mechanics", "G-07-algebra-motor-", 4 / 60),
            recording("Lunch ambulance after shuttle", "final-scenes", "rescue-shuttle-", 10 / 60),
        ],
        "Traffic, HUD and bumps": [
            recording("Acceleration and braking · Algebra", "final-mechanics", "UI-07-algebra-", .10),
            recording("Acceleration and braking · Lunch", "final-mechanics", "UI-07-lunch-", .10),
            recording("Lunch signal cycle", "final-mechanics", "G-03-lunch-", 31 / 60),
            recording("Fast speed bump", "final-scenes", "bump-156-fast-", 5 / 60),
        ],
    }
    return {
        "Title landmarks": title, "Mascots and bicycles": geometry, "Campus architecture": world,
        "Handbook": handbook, "Menus and HUD": group({}, {"": screens}),
        "Finish and failures": group({}, {"": endings}),
        "Motion": group({"Sequence": list(movement)}, movement),
        "Baseline sources": static_view([
            ("Unchanged executable · player close-up", "G-05-current-close"),
            ("Unchanged executable · gate", "W-01-second-gate"),
            ("Unchanged executable · canteen approach", "W-02-B-approach"),
        ], "baseline-native"),
    }


def data_url(key, scratch):
    file = EVIDENCE / key
    if not file.is_file():
        raise FileNotFoundError(file)
    if file.suffix == ".gif":
        return "data:image/gif;base64," + base64.b64encode(file.read_bytes()).decode()
    preview = scratch / "preview.jpg"
    subprocess.run(
        ["sips", "-s", "format", "jpeg", "-s", "formatOptions", "75", "-Z", "950",
         str(file), "--out", str(preview)],
        check=True, stdout=subprocess.DEVNULL,
    )
    return "data:image/jpeg;base64," + base64.b64encode(preview.read_bytes()).decode()


SCRIPT = """
const groups = JSON.parse(document.getElementById("groups").textContent);
const assets = JSON.parse(document.getElementById("assets").textContent);
const nav = document.querySelector("nav");
const panel = document.querySelector("section");
const make = (kind, parent, text) => {
  const node = document.createElement(kind);
  if (text) node.textContent = text;
  parent.appendChild(node);
  return node;
};
const activate = (name, active) => {
  nav.querySelectorAll("button").forEach(button => button.removeAttribute("aria-current"));
  active.setAttribute("aria-current","page");
  panel.replaceChildren();
  make("h2",panel,name);
  const group = groups[name];
  const controls = Object.entries(group.Options).map(([label, values]) => {
    const wrapper = make("label",panel,label);
    const select = make("select",wrapper);
    values.forEach(value => make("option",select,value));
    return select;
  });
  const gallery = make("div",panel);
  gallery.className = "gallery";
  const show = () => {
    gallery.replaceChildren();
    const key = controls.map(select => select.value).join("|");
    const frames = group.Frames[key];
    if (!frames) {
      make("p",gallery,"Choose the approach, oblique or postcard view for Zijing Canteen.");
      return;
    }
    frames.forEach(([label, path]) => {
      const figure = make("figure",gallery);
      const image = make("img",figure);
      image.src = assets[path];
      image.alt = label;
      image.loading = "lazy";
      make("figcaption",figure,label);
    });
  };
  controls.forEach(select => select.addEventListener("change",show));
  show();
};
Object.keys(groups).forEach(name => {
  const button = make("button",nav,name);
  button.addEventListener("click",() => activate(name,button));
});
nav.firstElementChild.click();
"""


def encode_page(groups, assets):
    markup = f"""<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Tsinghua Bike Rush · Milestone 4 native review</title><style>{STYLE}</style>
<main><header><h1>Visual Milestone 4</h1>
<p>Tsinghua Bike Rush · Intel Mac native review</p>
<p>Compare the two title landmarks, three mascot profiles, bicycle proportions and Teaching Six courtyard.
The frames and loops come from Raylib using scripted input and isolated staging where indicated.</p></header>
<nav aria-label="Review sections"></nav><section aria-label="Native evidence"></section>
<footer><p>Visual approval is open for the title landmark, mascot and bicycle proportions,
Teaching Six, and environmental density. All media is embedded for offline review.</p></footer></main>
<script id="groups" type="application/json">{json.dumps(groups, ensure_ascii=False)}</script>
<script id="assets" type="application/json">{json.dumps(assets)}</script>
<script>{SCRIPT}</script></html>"""
    (EVIDENCE / "review.html").write_text(markup, encoding="utf-8")


def geometry_sheet(groups, assets):
    frames = groups["Mascots and bicycles"]["Frames"]
    rows = []
    for vehicle in ("Bicycle", "Delivery e-bike"):
        for angle in ANGLES:
            figures = "".join(
                f'<figure><img src="{assets[path]}" alt="{html.escape(label)}"><figcaption>'
                f'{html.escape(label)}</figcaption></figure>'
                for label, path in frames[f"{vehicle}|{angle}"]
            )
            rows.append(f"<h2>{vehicle} · {angle}</h2><div class='gallery'>{figures}</div>")
    text = """<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Milestone 4 geometry comparison</title>"""
    text += f"""<style>{STYLE}
.gallery {{grid-template-columns:repeat(auto-fit,minmax(min(100%,180px),1fr))}}
h2 {{margin-top:1.2rem}}
</style><main><h1>Geometry comparison</h1>
<p>Raylib render captures under matched lighting and camera. The first column restores the original
mounted posture in the comparison runner. The remaining columns use the revised crank and animation.
A, B and C use the same bicycle. The last column lengthens the visible bicycle by 14% for review.</p>
{"".join(rows)}</main></html>"""
    (EVIDENCE / "geometry-comparison.html").write_text(text, encoding="utf-8")


def main():
    RECORDINGS.mkdir(parents=True, exist_ok=True)
    subprocess.run(
        ["clang", "-framework", "Foundation", "-framework", "ImageIO", "-framework", "CoreGraphics",
         str(ROOT / "tests/encode_review_frames.m"), "-o", str(RECORDINGS / "encode")],
        check=True,
    )
    groups = data_groups()
    keys = {path for group_data in groups.values()
            for frames in group_data["Frames"].values() for _, path in frames}
    with TemporaryDirectory(prefix="tbr-m4-") as temp:
        assets = {key: data_url(key, Path(temp)) for key in sorted(keys)}
        encode_page(groups, assets)
        geometry_sheet(groups, assets)
    print(f"Embedded {len(keys)} native stills and clips in {EVIDENCE / 'review.html'}")


if __name__ == "__main__":
    main()
