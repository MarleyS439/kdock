# Third-party notices

KDock is proprietary software (see [LICENSE](LICENSE)). It links dynamically to the third-party components
below, which are **not** included in this repository or in KDock's packages: they are installed
from your Linux distribution or from PyPI, and remain under their own licenses. The KDock license
does not change the rights those licenses grant for those components.

| Component | License | Source and license text |
| --- | --- | --- |
| Qt 6 (Core, Gui, Widgets, Qml, Quick, QuickControls2, DBus) | LGPL-3.0-only | <https://www.qt.io/licensing/open-source-lgpl-obligations> |
| KDE Frameworks 6 (CoreAddons, I18n, DBusAddons, StatusNotifierItem, IconThemes, WindowSystem) | LGPL-2.0-only OR LGPL-3.0-only (some files LGPL-2.0-or-later) | <https://develop.kde.org/products/frameworks/> |
| Kirigami | LGPL-2.0-only OR LGPL-3.0-only | <https://invent.kde.org/frameworks/kirigami> |

**Your rights under the LGPL.** The components above under the GNU Lesser General Public License
are used as shared libraries, unmodified. You may replace them with other compatible versions,
including versions you have modified, and the KDock license does not forbid the reverse engineering
needed to debug such modifications. The full license texts come with each component in your
distribution (usually under `/usr/share/licenses/`) and are also available at
<https://www.gnu.org/licenses/lgpl-3.0.html> and <https://www.gnu.org/licenses/old-licenses/lgpl-2.1.html>.

KDock talks to the **Docker** engine (Apache-2.0) through its command-line tool and socket; Docker is a separate program installed on your system and is not included with KDock. Docker is a trademark of Docker, Inc.; KDock is not affiliated with or endorsed by it.
