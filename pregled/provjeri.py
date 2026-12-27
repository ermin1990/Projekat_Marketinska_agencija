"""Provjerava projekat i pravi stanje.json za stranicu s pregledom.

Za main i granu svakog člana: kompajlira kod, traži funkcije koje su
najavljene u .h datotekama a nisu napisane i pokreće kratki demo.
Preostali posao čita iz zadataka (Issues) na GitHubu.

Pokretanje: python3 pregled/provjeri.py stanje.json
"""

import json
import os
import re
import subprocess
import sys
import tempfile
import urllib.request
from datetime import datetime, timezone
from pathlib import Path

REPO = "ermin1990/Projekat_Marketinska_agencija"

CLANOVI = [
    ("Ermin Selimović", "ermin-klijenti-ugovori", "Klijenti i ugovori", ["klijent", "datoteke"]),
    ("Damir Kanić", "damir-kampanje-budzeti", "Kampanje i budžeti", ["kampanja", "unos"]),
    ("Suljo Ćatić", "suljo-kanali-cjenovnici", "Kanali i cjenovnici", ["kanal", "izvoz"]),
    ("Kenan Gurda", "kenan-oglasi-plan-objava", "Oglasi i plan objava", ["oglas", "provjera"]),
    ("Muamer Kuralić", "muamer-dnevni-ucinak", "Dnevni učinak oglasa", ["ucinak", "izvjestaj"]),
]

DEMO = [
    ("1", "Klijenti i ugovori"),
    ("2", "Kampanje i budžeti"),
    ("3", "Kanali i cjenovnici"),
    ("4", "Oglasi i plan objava"),
    ("5", "Dnevni učinak oglasa"),
    ("6", "Zajednički izvještaj"),
    ("7", "Izvoz podataka"),
    ("8", "Provjera datoteka"),
    ("9", "Pogrešan izbor"),
]

U_IZRADI = "još u izradi"
NAJVISE_ISPISA = 4000


def git(*argumenti):
    return subprocess.run(
        ["git", *argumenti], check=True, capture_output=True, text=True
    ).stdout.strip()


def raspakuj(grana, mapa):
    arhiva = subprocess.run(
        ["git", "archive", f"origin/{grana}"], check=True, capture_output=True
    ).stdout
    subprocess.run(["tar", "-x", "-C", str(mapa)], input=arhiva, check=True)


def kompajliraj(mapa):
    izvori = sorted(str(p.relative_to(mapa)) for p in mapa.glob("src/*.c"))
    rezultat = subprocess.run(
        ["gcc", "-std=c17", "-Wall", "-Wextra", "-pedantic", *izvori, "-o", "agencija"],
        cwd=mapa, capture_output=True, text=True, errors="replace", timeout=120,
        env={**os.environ, "LC_ALL": "C"},
    )
    poruke = rezultat.stderr.strip()
    return {
        "radi": rezultat.returncode == 0,
        "upozorenja": len(re.findall(r"\bwarning:", poruke)),
        "poruke": poruke[:NAJVISE_ISPISA],
    }


def napisane_funkcije(mapa):
    """Nazivi funkcija koje imaju tijelo u nekoj .c datoteci."""
    nazivi = set()
    for datoteka in mapa.glob("src/*.c"):
        tekst = datoteka.read_text(encoding="utf-8", errors="replace")
        nazivi.update(re.findall(r"^\w[\w\s\*]*?\b(\w+)\s*\([^;{}]*\)\s*\{", tekst, re.M))
    return nazivi


def pregledaj_modul(mapa, naziv, napisane):
    zaglavlje = mapa / "src" / f"{naziv}.h"
    izvor = mapa / "src" / f"{naziv}.c"
    najavljene = []
    if zaglavlje.exists():
        tekst = zaglavlje.read_text(encoding="utf-8", errors="replace")
        najavljene = re.findall(r"^\w[\w\s\*]*?\b(\w+)\s*\([^;{}]*\)\s*;", tekst, re.M)
    kod = izvor.read_text(encoding="utf-8", errors="replace") if izvor.exists() else ""
    nedostaju = [f for f in najavljene if f not in napisane]
    if not izvor.exists():
        stanje = "nema datoteke"
    elif U_IZRADI in kod:
        stanje = "početni kostur"
    elif nedostaju:
        stanje = "u izradi"
    else:
        stanje = "sve funkcije napisane"
    return {
        "naziv": f"{naziv}.c",
        "stanje": stanje,
        "redova": len(kod.splitlines()),
        "najavljeno": len(najavljene),
        "nedostaju": nedostaju,
    }


def pokreni_demo(mapa):
    """Svaku opciju pokreće zasebno, da pad jedne ne sakrije ostale."""
    koraci = []
    for izbor, naziv in DEMO:
        with tempfile.TemporaryFile() as ispis:
            try:
                proces = subprocess.run(
                    # ograničena veličina datoteke zaustavlja beskonačan ispis
                    ["sh", "-c", "ulimit -f 2048; exec ./agencija"],
                    cwd=mapa, input=f"{izbor}\n0\n0\n0\n".encode(),
                    stdout=ispis, stderr=subprocess.STDOUT, timeout=5,
                )
                kod = proces.returncode
            except subprocess.TimeoutExpired:
                kod = None
            ispis.seek(0)
            tekst = ispis.read(200_000).decode("utf-8", errors="replace")

        dio = tekst.split("Izbor > ", 1)[-1].split("=== MARKETINŠKA AGENCIJA ===")[0].strip()
        if kod is None:
            stanje = "zaglavio se"
        elif kod != 0:
            stanje = "pao"
        elif U_IZRADI in dio:
            stanje = "još u izradi"
        else:
            stanje = "radi"
        koraci.append({"izbor": izbor, "naziv": naziv, "stanje": stanje, "ispis": dio[:NAJVISE_ISPISA]})
    return koraci


def pregledaj_granu(grana, moduli):
    try:
        zadnji = git("log", "-1", "--format=%h%x09%cI%x09%s", f"origin/{grana}")
    except subprocess.CalledProcessError:
        return None
    oznaka, vrijeme, poruka = zadnji.split("\t", 2)
    with tempfile.TemporaryDirectory() as privremena:
        mapa = Path(privremena)
        raspakuj(grana, mapa)
        kod = kompajliraj(mapa)
        napisane = napisane_funkcije(mapa)
        return {
            "grana": grana,
            "ispred": int(git("rev-list", "--count", f"origin/main..origin/{grana}")),
            "iza": int(git("rev-list", "--count", f"origin/{grana}..origin/main")),
            "commit": {"oznaka": oznaka, "vrijeme": vrijeme, "poruka": poruka},
            "kompajliranje": kod,
            "moduli": [pregledaj_modul(mapa, m, napisane) for m in moduli],
            "demo": pokreni_demo(mapa) if kod["radi"] else [],
        }


def procitaj_zadatke(token):
    zaglavlja = {"Accept": "application/vnd.github+json", "User-Agent": "pregled-projekta"}
    if token:
        zaglavlja["Authorization"] = f"Bearer {token}"
    zahtjev = urllib.request.Request(
        f"https://api.github.com/repos/{REPO}/issues?state=all&per_page=100", headers=zaglavlja
    )
    with urllib.request.urlopen(zahtjev, timeout=30) as odgovor:
        svi = json.load(odgovor)

    zadaci = []
    for z in svi:
        if "pull_request" in z:
            continue
        tekst = z["body"] or ""
        zatvoren = z["state"] == "closed"
        radi = re.search(r"\*\*Ko radi:\*\*\s*(.+)", tekst)
        veze = re.search(r"\*\*Oslanja se na:\*\*\s*(.+)", tekst)
        zadaci.append({
            "broj": z["number"],
            "naslov": z["title"],
            "link": z["html_url"],
            "zatvoren": zatvoren,
            "osoba": radi.group(1).strip() if radi else "nije dodijeljeno",
            "stavke": [
                {"tekst": t.strip().replace("`", ""), "gotovo": zatvoren or x.lower() == "x"}
                for x, t in re.findall(r"^\s*- \[([ xX])\]\s*(.+)$", tekst, re.M)
            ],
            "oslanja": [int(b) for b in re.findall(r"#(\d+)", veze.group(1))] if veze else [],
        })
    otvoreni = {z["broj"] for z in zadaci if not z["zatvoren"]}
    for z in zadaci:
        z["ceka"] = [b for b in z.pop("oslanja") if b in otvoreni]
    return sorted(zadaci, key=lambda z: z["broj"])


def main():
    izlaz = Path(sys.argv[1] if len(sys.argv) > 1 else "stanje.json")
    # uklanja se iz okruženja da ga programi s grana ne naslijede
    token = os.environ.pop("GITHUB_TOKEN", None)
    svi_moduli = [m for _, _, _, moduli in CLANOVI for m in moduli]
    stanje = {
        "vrijeme": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "repo": f"https://github.com/{REPO}",
        "main": pregledaj_granu("main", svi_moduli),
        "clanovi": [
            {"ime": ime, "modul": modul, "rad": pregledaj_granu(grana, moduli)}
            for ime, grana, modul, moduli in CLANOVI
        ],
        "zadaci": procitaj_zadatke(token),
    }
    izlaz.write_text(json.dumps(stanje, ensure_ascii=False, indent=1), encoding="utf-8")
    print(f"Napravljeno: {izlaz}")


if __name__ == "__main__":
    main()
