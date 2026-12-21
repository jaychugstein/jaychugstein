# Puts the games on the profile page in order of popularity (most downloaded first).
# Runs once a day on GitHub (see .github/workflows/popular.yml). To add a new game:
# put it at the TOP of games.json (newest first) and add its title screen as images/<repo>.png.
# POOM apps work the same way, in apps.json. They link to their repo, since they need a real POOM.
import base64, json, os, urllib.request

USER = "jaychugstein"
here = os.path.dirname(os.path.abspath(__file__))
root = os.path.dirname(here)
games = json.load(open(os.path.join(root, "games.json")))
apps = json.load(open(os.path.join(root, "apps.json")))

def downloads(repo):
    # For each release, count its most-downloaded file (FX games come as 2-3 files, so adding
    # them all up would count one person 3 times). Then add up all the releases.
    req = urllib.request.Request(f"https://api.github.com/repos/{USER}/{repo}/releases?per_page=100",
                                 headers={"Accept": "application/vnd.github+json"})
    token = os.environ.get("GITHUB_TOKEN")
    if token: req.add_header("Authorization", f"Bearer {token}")
    try:
        rel = json.load(urllib.request.urlopen(req, timeout=30))
    except Exception as e:
        raise SystemExit(f"{repo}: couldn't read downloads ({e}), so the page is left as it was")
    return sum(max([a["download_count"] for a in r.get("assets", [])] or [0]) for r in rel)

def popular(things):
    for i, g in enumerate(things):
        g["downloads"], g["newest"] = downloads(g["repo"]), i
        print(f'{g["downloads"]:6}  {g["name"]}')
    things.sort(key=lambda g: (-g["downloads"], g["newest"]))   # most popular first; ties stay newest first

def tiles(things, link, width=32):
    return "\n".join(f'<a href="{link.format(g["repo"])}"><img src="images/{g["repo"]}.png" alt="{g["name"]}" width="{width}%"></a>'
                     for g in things)

popular(games)
popular(apps)

def tip_bar():
    # The tip goal bar: edit tips.json (raised and goal) and the page and bar update themselves.
    t = json.load(open(os.path.join(root, "tips.json")))
    raised, goal, money = float(t["raised"]), float(t["goal"]), t.get("money", "$")
    def amt(x): return f"{money}{x:,.0f}" if x == int(x) else f"{money}{x:,.2f}"
    share = 0 if goal <= 0 else max(0.0, min(1.0, raised / goal))
    cur = (" " + t["currency"]) if t.get("currency") else ""
    words = "GOAL REACHED, THANK YOU!" if share >= 1 else f"{amt(raised)} OF {amt(goal)}{cur} TOWARD {t['saving_for'].upper()}"
    words = words.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
    font = base64.b64encode(open(os.path.join(here, "poppins-bold-caps.woff"), "rb").read()).decode()
    W, H, r = 836, 70, 14
    fill = f'<rect width="{max(2 * r, W * share):.1f}" height="{H}" rx="{r}" fill="#35E07A"/>' if share > 0 else ""
    svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">
<style>@font-face{{font-family:"PoppinsCaps";src:url(data:font/woff;base64,{font}) format("woff");font-weight:700}}
text{{font-family:"PoppinsCaps",Verdana,Arial,sans-serif;font-weight:700;font-size:28px;letter-spacing:2px}}</style>
<clipPath id="c"><rect width="{W}" height="{H}" rx="{r}"/></clipPath>
<g clip-path="url(#c)"><rect width="{W}" height="{H}" fill="#E4E8EE"/>{fill}</g>
<text x="{W / 2}" y="{H / 2 + 10}" text-anchor="middle" fill="#041628">{words}</text>
</svg>
'''
    open(os.path.join(root, "images", "tip-goal.svg"), "w").write(svg)
    return f"{amt(raised)} of {amt(goal)}{cur} toward {t['saving_for']}"

goal_words = tip_bar()
readme = f'''<p align="center">
  <img src="images/header.gif" alt="Jay Chugstein: Arduboy games" width="512">
</p>

<p align="center">
  <b>Handheld games for the Arduboy, by Jay Chugstein.</b><br>
  Tap a game to play it right in your browser.<br>
  Sorted by Popularity
</p>

<p align="center">
{tiles(games, f"https://{USER}.github.io/{{}}/")}
</p>

<p align="center">
<a href="https://github.com/{USER}/Arduboy-Collection"><img src="images/download-all-15-arduboy.png" alt="Download all 15 to Arduboy" width="418"></a><br>
<a href="https://{USER}.github.io/POOM-Apps/#arduboy"><img src="images/download-all-15-poom.png" alt="Download all 15 to POOM" width="418"></a>
</p>

<br>

<p align="center">
  <img src="images/divider.png" alt="" width="90%">
</p>

<br>

<p align="center">
  <img src="images/poom-header.gif" alt="Jay Chugstein: POOM apps" width="512">
</p>

<p align="center">
  <b>Apps for the POOM, by Jay Chugstein.</b><br>
  One finds creatures. One finds ghosts. One wants to dance. One already knows. One is losing its marbles.<br>
  Tap one to see more and get it for your POOM.
</p>

<p align="center">
{tiles(apps, f"https://github.com/{USER}/{{}}", 42)}
</p>

<p align="center">
<a href="https://github.com/{USER}/POOM-Apps"><picture><source media="(prefers-color-scheme: light)" srcset="images/poom-flasher-black.png"><img src="images/poom-flasher.png" alt="Flash an app to POOM" width="418"></picture></a>
</p>

<br>

<p align="center">
  <b>Tips go straight back into new games and apps.</b><br>
  They pay for the Claude credits I build with, and for new devices to bring the games to, like another POOM, the CHGame and a Cardputer.
</p>

<p align="center">
<img src="images/tip-goal.svg" alt="{goal_words}" width="418"><br>
<a href="https://paypal.me/jordandelarge"><img src="images/tip-jay-paypal.png" alt="Tip Jay on PayPal" width="418"></a>
</p>
'''
open(os.path.join(root, "README.md"), "w").write(readme)
