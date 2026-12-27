"""The remote supports the same messages and format arguments in all languages."""
from pathlib import Path
import re
from xml.etree import ElementTree

res = Path(__file__).resolve().parents[1] / "app/src/main/res"

def formats(folder):
    messages = {}
    for item in ElementTree.parse(res / folder / "strings.xml").iter("string"):
        name = item.attrib["name"]
        assert name not in messages, (folder, name)
        assert item.text and item.text.strip(), (folder, name)
        messages[name] = sorted(re.findall(r"%[0-9]+\$[dsf]", item.text))
    return messages

default = formats("values")
for language in ("values-en", "values-es"):
    translated = formats(language)
    assert translated.keys() == default.keys(), (language, translated.keys() ^ default.keys())
    for key in default:
        assert translated[key] == default[key], (language, key)
print(f"Android resources OK for {len(default)} messages in three languages")
