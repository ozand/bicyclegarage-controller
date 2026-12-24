"""English GTK 3 front end for explicit, local StickS3 app-only updates."""

from pathlib import Path
import subprocess
from threading import Thread

from update import load_bundle, verified_backup

TOOLS = Path.home() / ".local/share/bg-controller-tools/esptool/bin/python"
UPDATER = Path(__file__).resolve().with_name("update.py")
PORTS = Path("/dev/serial/by-id")


def update_command(bundle, backup, digest, port):
    """Validate local inputs only. The CLI repeats all checks before writing."""
    if not bundle or not backup or not digest.strip() or not port:
        raise ValueError("Select both folders, enter the trusted digest and choose a USB link.")
    link = Path(port)
    if link.parent != PORTS or not link.is_symlink() or not link.exists():
        raise ValueError("Reconnect the board and refresh the USB links.")
    _, actual = load_bundle(Path(bundle))
    if actual != digest.strip().lower():
        raise ValueError("The bundle does not match the trusted SHA-256.")
    verified_backup(Path(backup))
    if not TOOLS.is_file() or not UPDATER.is_file() or not UPDATER.with_name("backup.py").is_file():
        raise ValueError("Missing maintenance tools. Check the setup instructions.")
    return [str(TOOLS), str(UPDATER), "--bundle", bundle, "--sha256", actual,
            "--backup", backup, "--port", port, "--confirmed-stick", "--update"]


def main():
    import gi
    gi.require_version("Gtk", "3.0")
    from gi.repository import GLib, Gtk

    window = Gtk.Window(title="BicycleGarage · StickS3 maintenance")
    window.set_default_size(580, -1)
    window.set_border_width(20)
    grid = Gtk.Grid(column_spacing=12, row_spacing=12)
    window.add(grid)
    grid.attach(Gtk.Label(label="Update the StickS3 application over USB", xalign=0), 0, 0, 3, 1)
    bundle = Gtk.FileChooserButton(title="Select firmware bundle", action=Gtk.FileChooserAction.SELECT_FOLDER)
    backup = Gtk.FileChooserButton(title="Select verified backup", action=Gtk.FileChooserAction.SELECT_FOLDER)
    digest = Gtk.Entry(placeholder_text="SHA-256 supplied by the trusted build")
    ports = Gtk.ComboBoxText()
    for i, (name, field) in enumerate([("Firmware bundle", bundle), ("Backup folder", backup),
                                       ("Expected digest", digest), ("USB link", ports)], 1):
        field.set_hexpand(True)
        grid.attach(Gtk.Label(label=name, xalign=0), 0, i, 1, 1)
        grid.attach(field, 1, i, 1 if field is ports else 2, 1)
    refresh = Gtk.Button(label="Refresh")
    grid.attach(refresh, 2, 4, 1, 1)
    status = Gtk.Label(xalign=0)
    status.set_line_wrap(True)
    status.set_max_width_chars(70)
    grid.attach(status, 0, 5, 3, 1)
    review = Gtk.Button(label="Review update…")
    grid.attach(review, 0, 6, 3, 1)
    window.connect("delete-event", lambda *_: not grid.get_sensitive())
    window.connect("destroy", Gtk.main_quit)

    def scan(*_):
        ports.remove_all()
        for link in sorted(PORTS.glob("*")):
            if link.is_symlink() and link.exists():
                ports.append_text(str(link))
        ports.set_active(-1)
        status.set_text("Identify the StickS3 by unplugging and reconnecting it. Refresh and select its link.")

    def finish(message):
        grid.set_sensitive(True)
        ports.set_active(-1)
        backup.unselect_all()
        status.set_text(message)
        return False

    def run(command):
        try:
            result = subprocess.run(command, capture_output=True, text=True, errors="replace")
            message = "Update verified. Check the controller after restart."
            if result.returncode:
                lines = (result.stderr or result.stdout).strip().splitlines()
                message = "Update failed. " + (lines[-1][:240] if lines else "Check the board and backup.")
        except OSError as error:
            message = str(error)
        GLib.idle_add(finish, message)

    def confirm(*_):
        port = ports.get_active_text()
        try:
            command = update_command(bundle.get_filename(), backup.get_filename(), digest.get_text(), port)
        except (ValueError, OSError) as error:
            status.set_text(str(error))
            return
        dialog = Gtk.MessageDialog(transient_for=window, modal=True, message_type=Gtk.MessageType.WARNING,
                                   text="Update this physically confirmed StickS3?")
        dialog.format_secondary_text(f"{port}\n\nBundle: {bundle.get_filename()}\n"
                                     f"Backup: {backup.get_filename()}\n\n"
                                     "This replaces the app on the selected board. Keep USB connected.")
        dialog.add_button("Cancel", Gtk.ResponseType.CANCEL)
        dialog.add_button("I identified this board — update app", Gtk.ResponseType.OK)
        dialog.set_default_response(Gtk.ResponseType.CANCEL)
        response = dialog.run()
        dialog.destroy()
        if response == Gtk.ResponseType.OK:
            grid.set_sensitive(False)
            status.set_text("Verifying and updating. Keep the controller connected.")
            Thread(target=run, args=(command,)).start()

    refresh.connect("clicked", scan)
    review.connect("clicked", confirm)
    scan()
    window.show_all()
    Gtk.main()


if __name__ == "__main__":
    main()
