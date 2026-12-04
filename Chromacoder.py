#!/usr/bin/env python3

from pathlib import Path
import tkinter as tk
from tkinter import filedialog, messagebox
from PIL import Image

CHARSET = (
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "abcdefghijklmnopqrstuvwxyz"
    "0123456789"
    " .,!?;:'\"-_/\\()[]{}@#$%&*+=<>"
)

CHANNEL_LEVELS = (0, 51, 102, 153, 204, 255)


def build_colour_table():
    colours = []

    for red in CHANNEL_LEVELS:
        for green in CHANNEL_LEVELS:
            for blue in CHANNEL_LEVELS:
                colours.append((red, green, blue))

    return {
        character: colours[index]
        for index, character in enumerate(CHARSET)
    }


CHAR_TO_RGB = build_colour_table()
RGB_TO_CHAR = {rgb: character for character, rgb in CHAR_TO_RGB.items()}


def encode(message, output_path):
    if not message:
        raise ValueError("The message cannot be empty.")

    lines = message.split("\n")

    if any(len(line) > 1000 for line in lines):
        raise ValueError("Each line can contain a maximum of 1000 characters.")

    unsupported = sorted(set(message) - set(CHARSET) - {"\n"})

    if unsupported:
        raise ValueError(
            "Unsupported character(s): "
            + ", ".join(repr(character) for character in unsupported)
        )

    width = max(1, max(len(line) for line in lines))

    image = Image.new("RGBA", (width, len(lines)), (0, 0, 0, 0))

    for y, line in enumerate(lines):
        for x, character in enumerate(line):
            red, green, blue = CHAR_TO_RGB[character]

            image.putpixel(
                (x, y),
                (red, green, blue, x + 1)
            )

    path = Path(output_path).expanduser()

    if path.suffix.lower() != ".png":
        path = path.with_suffix(".png")

    path.parent.mkdir(parents=True, exist_ok=True)
    image.save(path, format="PNG")

    return path


def decode(input_path):
    path = Path(input_path).expanduser()

    if not path.is_file():
        raise FileNotFoundError("File not found.")

    with Image.open(path) as source:
        if source.format != "PNG":
            raise ValueError("Please select a PNG image.")

        image = source.convert("RGBA")

    decoded_lines = []

    for y in range(image.height):
        positioned_characters = []

        for x in range(image.width):
            red, green, blue, alpha = image.getpixel((x, y))

            if alpha == 0:
                continue

            rgb = (red, green, blue)

            if rgb not in RGB_TO_CHAR:
                raise ValueError("The image contains an unknown colour.")

            positioned_characters.append(
                (alpha, RGB_TO_CHAR[rgb])
            )

        positioned_characters.sort(key=lambda item: item[0])

        alphas = [
            alpha for alpha, _ in positioned_characters
        ]

        if alphas != list(range(1, len(alphas) + 1)):
            raise ValueError(
                "The image is damaged or contains missing positions."
            )

        decoded_lines.append(
            "".join(character for _, character in positioned_characters)
        )

    return "\n".join(decoded_lines)


def encode_message():
    message = message_input.get("1.0", "end-1c")

    if not message:
        messagebox.showerror("Chromacode", "Enter a message first.")
        return

    filename = filedialog.asksaveasfilename(
        title="Save Chromacode image",
        defaultextension=".png",
        filetypes=[("PNG image", "*.png")],
        initialfile="chromacode.png",
    )

    if not filename:
        return

    try:
        path = encode(message, filename)

        messagebox.showinfo(
            "Chromacode",
            f"Image saved to:\n{path}"
        )

    except (ValueError, OSError) as error:
        messagebox.showerror("Chromacode", str(error))


def decode_image():
    filename = filedialog.askopenfilename(
        title="Open Chromacode image",
        filetypes=[("PNG image", "*.png")],
    )

    if not filename:
        return

    try:
        message = decode(filename)

        decoded_output.delete("1.0", "end")
        decoded_output.insert("1.0", message)

    except (ValueError, OSError) as error:
        messagebox.showerror("Chromacode", str(error))


root = tk.Tk()
root.title("Chromacode")
root.resizable(False, False)

tk.Label(
    root,
    text="Message to encode:"
).pack(anchor="w", padx=10, pady=(10, 2))

message_input = tk.Text(
    root,
    width=55,
    height=6,
    wrap="word"
)
message_input.pack(padx=10, pady=(0, 8))

tk.Button(
    root,
    text="Encode and save PNG",
    command=encode_message
).pack(anchor="w", padx=10, pady=(0, 12))

tk.Label(
    root,
    text="Decode an image:"
).pack(anchor="w", padx=10, pady=(0, 2))

tk.Button(
    root,
    text="Open PNG image",
    command=decode_image
).pack(anchor="w", padx=10, pady=(0, 8))

tk.Label(
    root,
    text="Decoded message:"
).pack(anchor="w", padx=10, pady=(0, 2))

decoded_output = tk.Text(
    root,
    width=55,
    height=6,
    wrap="word"
)
decoded_output.pack(padx=10, pady=(0, 10))

root.mainloop()
