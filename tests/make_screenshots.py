#!/usr/bin/env python3
"""Render captured terminal transcripts as PNG images.

The assignment asks for screenshots or captured logs; this script turns the
captured logs in tests/logs/ into terminal-style screenshots in screenshots/.

Usage:  python3 tests/make_screenshots.py
"""

import os

from PIL import Image, ImageDraw, ImageFont

FONT_PATH = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
FONT_SIZE = 15
LINE_HEIGHT = 21
PADDING = 18
BACKGROUND = (30, 30, 30)
BAR = (52, 52, 52)
TEXT = (224, 224, 224)
PROMPT = (106, 190, 122)
ERROR = (240, 135, 113)

SHOTS = [
    ("pty_session.log", "screenshots/01_terminal_session.png",
     "minishell - full interactive session (pseudo-terminal)"),
    ("20_syntax_errors.log", "screenshots/02_syntax_errors.png",
     "minishell - syntax errors are reported and the loop survives"),
    ("17_unknown_command.log", "screenshots/03_command_errors.png",
     "minishell - unknown command and not-executable errors"),
    ("13_redirect_builtin.log", "screenshots/04_redirection.png",
     "minishell - redirection of a built-in command"),
    ("14_pipeline.log", "screenshots/05_pipeline.png",
     "minishell - a single pipeline"),
    ("09_assignment.log", "screenshots/06_environment.png",
     "minishell - NAME=value assignment and $VAR expansion"),
]


def render(source, destination, title):
    with open(source, "r", encoding="utf-8") as handle:
        lines = handle.read().replace("\t", "    ").split("\n")
    while lines and lines[-1] == "":
        lines.pop()

    font = ImageFont.truetype(FONT_PATH, FONT_SIZE)
    title_font = ImageFont.truetype(FONT_PATH, FONT_SIZE - 2)

    widths = [font.getlength(line) for line in lines]
    width = int(max(widths + [font.getlength(title)]) + PADDING * 2)
    width = max(width, 700)
    bar_height = 28
    height = bar_height + PADDING * 2 + LINE_HEIGHT * len(lines)

    image = Image.new("RGB", (width, height), BACKGROUND)
    draw = ImageDraw.Draw(image)
    draw.rectangle([0, 0, width, bar_height], fill=BAR)
    draw.text((12, 6), title, font=title_font, fill=(200, 200, 200))

    y = bar_height + PADDING
    for line in lines:
        x = PADDING
        if line.startswith("minishell> "):
            draw.text((x, y), "minishell> ", font=font, fill=PROMPT)
            x += font.getlength("minishell> ")
            draw.text((x, y), line[len("minishell> "):], font=font, fill=TEXT)
        elif line.startswith("minishell: "):
            draw.text((x, y), "minishell: ", font=font, fill=ERROR)
            x += font.getlength("minishell: ")
            draw.text((x, y), line[len("minishell: "):], font=font, fill=TEXT)
        else:
            draw.text((x, y), line, font=font, fill=TEXT)
        y += LINE_HEIGHT

    os.makedirs(os.path.dirname(destination), exist_ok=True)
    image.save(destination)
    print("wrote %s (%dx%d)" % (destination, width, height))


def main():
    for source, destination, title in SHOTS:
        render(os.path.join("tests/logs", source), destination, title)


if __name__ == "__main__":
    main()
