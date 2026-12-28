"""Offline integrity checks for the shipped release and IPTV source snapshots."""
from pathlib import Path
from urllib.parse import urlsplit
import hashlib
import re

root = Path(__file__).resolve().parents[1] / "Platform/Xbox360"
store = root / "StoreDefaults"
release = root / "ReleaseDefaults"

def rows(path):
    return [line.split("\t") for line in path.read_text(encoding="utf-8").splitlines()
            if line and not line.startswith("#")]

def allowed_url(value, hosts):
    parsed = urlsplit(value)
    assert parsed.scheme == "https" and parsed.hostname in hosts, value
    assert parsed.username is None and parsed.password is None and not parsed.fragment
    assert parsed.port is None or parsed.port == 443

hosts = {line.strip() for line in (store / "infinity360-store-hosts.txt").read_text().splitlines()
         if line.strip() and not line.startswith("#")}
assert len(hosts) <= 32
items = set()
def validate_items(path, prefix=""):
    for fields in rows(path):
        assert len(fields) == 8
        id_, category, name, version, size, digest, url, rights = fields
        id_ = prefix + id_
        assert re.fullmatch(r"[a-z0-9_-]{1,32}", id_) and id_ not in items
        assert category in {"app", "homebrew", "emulator"}
        assert name and version and rights and 0 < int(size) <= 512 * 1024**2
        assert re.fullmatch(r"[0-9a-f]{64}", digest)
        allowed_url(url, hosts)
        assert urlsplit(url).hostname == "github.com" and "/releases/download/" in url
        items.add(id_)

validate_items(store / "aurorax-store.tsv")
sources = set()
for source, name, url, size, digest in rows(store / "infinity360-providers.tsv"):
    assert re.fullmatch(r"[a-z0-9_-]{1,12}", source) and source not in sources and name
    allowed_url(url, hosts)
    assert url.endswith(f"/StoreDefaults/Catalogs/{source}.tsv")
    path = store / "Catalogs" / (source + ".tsv")
    data = path.read_bytes()
    assert len(data) == int(size) and hashlib.sha256(data).hexdigest() == digest
    validate_items(path, source + "-")
    sources.add(source)
assert sources == {"andromeda", "xstore", "homebrewplus"}
assert len(items) == 12

playlist = (release / "playlist.m3u").read_text(encoding="utf-8").splitlines()
assert playlist[0] == "#EXTM3U"
ids, urls = set(), set()
for index in range(1, len(playlist), 2):
    meta, url = playlist[index:index+2]
    assert meta.startswith("#EXTINF:")
    id_ = re.search(r'tvg-id="([^"]+)"', meta).group(1)
    assert id_ not in ids and url not in urls
    assert 'group-title="' in meta
    allowed_url(url, hosts)
    assert urlsplit(url).path.endswith(".m3u8")
    ids.add(id_)
    urls.add(url)
assert len(ids) == 7 and {"CanalGov.br", "CanalEducacao.br"} <= ids
assert "TV Senado" in (release / "IPTV-FONTES.txt").read_text(encoding="utf-8")
print(f"Default catalogue: {len(items)} packages, {len(sources)} pinned sources, {len(ids)} IPTV entries")
