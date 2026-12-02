# References and third-party notices

## Reference project

The repository organization and modular-controller presentation were informed by
[Pavan Nikhil's smart-dehumidifier](https://github.com/PAVAN-NIKHIL-993/SIH_2026_022/tree/5af194799d7dc97796b2da928e5fc46a8cdcb6bf/smart-dehumidifier),
pinned to commit `5af194799d7dc97796b2da928e5fc46a8cdcb6bf`. Its project LICENSE is MIT,
even though the enclosing GitHub repository does not advertise a root license.

AgriDry's coffee-session controller, mass-balance model integration, dashboard, storage format,
safety interlocks and hardware adapters are maintained here as a distinct implementation.
The reference targets incense/dehumidification with different sensors, wiring, temperatures
and power assumptions. Those recipes and production-readiness claims do **not** apply to
AgriDry. The user-provided sketch also informed the requested feature set; live credentials
from that sketch are deliberately not reproduced.

The reference notice is retained for reference-derived/adapted material; it does not relicense
AgriDry's independently authored code or alter the rights reserved by [LICENSE](LICENSE).

```text
MIT License

Copyright (c) 2026 Pavan Nikhil

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## Build dependencies

External libraries are downloaded by PlatformIO or Arduino Library Manager, not vendored.
See [compliance/README.md](compliance/README.md) for the dependency inventory, license links,
and the need to review transitive notices before redistributing binaries. Generated
`dashboard.h` contains only the maintained local `web/` assets; it uses no CDN, remote font,
analytics service, copied product imagery or bundled third-party JavaScript framework.
