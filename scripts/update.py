# Builds the profile page, README.md. POOM first, then Arduboy, newest first in each part.
# To add an Arduboy game: put it at the TOP of games.json and add its title screen as images/<repo>.png.
# To add a POOM app: same thing in apps.json.
# Then run: python3 scripts/update.py
import json, os

USER = "jaychugstein"
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
games = json.load(open(os.path.join(root, "games.json")))
apps = json.load(open(os.path.join(root, "apps.json")))

def tiles(things, link, width=32):
    return "\n".join(f'<a href="{link.format(g["repo"])}"><img src="images/{g["repo"]}.png" alt="{g["name"]}" width="{width}%"></a>'
                     for g in things)

readme = f'''<p align="center">
  <img src="images/poom-header.gif" alt="Jay Chugstein: POOM apps" width="512">
</p>

<p align="center">
  <b>Games and gadgets for the POOM, by Jay Chugstein.</b><br>
  Tap one to see more and get it for your POOM.
</p>

<p align="center">
{tiles(apps, f"https://github.com/{USER}/{{}}")}
</p>

<p align="center">
<a href="https://github.com/{USER}/POOM-Apps"><img src="images/poom-flasher.png" alt="Flash an app to POOM" width="418"></a>
</p>

<br>

<p align="center">
  <img src="images/divider.png" alt="" width="90%">
</p>

<br>

<p align="center">
  <img src="images/header.gif" alt="Jay Chugstein: Arduboy games" width="512">
</p>

<p align="center">
  <b>Handheld games for the Arduboy, by Jay Chugstein.</b><br>
  Tap a game to play it right in your browser.
</p>

<p align="center">
{tiles(games, f"https://{USER}.github.io/{{}}/")}
</p>

<p align="center">
<a href="https://github.com/{USER}/Arduboy-Collection"><img src="images/download-all-15-arduboy.png" alt="Download all 15 to Arduboy" width="418"></a>
</p>

<p align="center">
<a href="https://{USER}.github.io/POOM-Apps/#arduboy"><img src="images/download-all-15-poom.png" alt="Download all 15 to POOM" width="418"></a>
</p>

<br>

<p align="center">
  <img src="images/divider.png" alt="" width="90%">
</p>

<br>

<p align="center">
  <b>On The Prowl with Jay Chugstein</b><br>
  A family-friendly nature show about Ontario and international wildlife, with a retro educational-TV feel.
</p>

<p align="center">
<a href="https://youtube.com/playlist?list=PL4qncU6983oVX363t1H874okQi3zF4ynn"><img src="images/on-the-prowl-youtube.png" alt="Watch Jay On YouTube" width="418"></a><br>
<a href="https://paypal.me/jordandelarge"><img src="images/tip-jay-paypal.png" alt="Tip Jay on PayPal" width="280"></a>
</p>
'''
open(os.path.join(root, "README.md"), "w").write(readme)
