"""Package the portable C field player in an offline HTML file."""
from base64 import b64encode
from pathlib import Path
import sys

wasm, destination = map(Path, sys.argv[1:])
template = Path("web/field.html").read_text(encoding="utf-8")
notice = Path("third_party/lakesnes/LICENSE.txt").read_text(encoding="utf-8")
template += f"\n<!-- Gaussian interpolation coefficients from LakeSnes\n{notice}-->\n"
destination.write_text(template.replace("FIELD_WASM_BASE64", b64encode(wasm.read_bytes()).decode("ascii")),
                       encoding="utf-8")
