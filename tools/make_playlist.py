#!/usr/bin/env python3
import os
import json
import sys

def make_playlist(folder):
    entries = []
    for f in os.listdir(folder):
        if f.lower().endswith(('.bmp', '.rgba', '.png', '.jpg')):
            entries.append({
                "url": f"/photos/{f}",
                "title": f
            })
    
    with open("playlist.json", "w") as f:
        json.dump(entries, f, indent=2)
    print("Created playlist.json")

if __name__ == "__main__":
    make_playlist(".")
