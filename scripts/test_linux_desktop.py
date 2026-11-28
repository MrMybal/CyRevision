"""Render the real installed Avalonia app with a private profile (run under Xvfb)."""
import argparse
import ctypes
import json
import os
from pathlib import Path
import subprocess
import time


def close_window(window):
    # WM_DELETE_WINDOW asks Avalonia to close normally, unlike XDestroyWindow.
    class Message(ctypes.Structure):
        _fields_ = [('type', ctypes.c_int), ('serial', ctypes.c_ulong), ('send_event', ctypes.c_int),
                    ('display', ctypes.c_void_p), ('window', ctypes.c_ulong), ('message_type', ctypes.c_ulong),
                    ('format', ctypes.c_int), ('data', ctypes.c_long * 5)]
    class Event(ctypes.Union):
        _fields_ = [('message', Message), ('padding', ctypes.c_long * 24)]
    x11 = ctypes.CDLL('libX11.so.6')
    x11.XOpenDisplay.argtypes = [ctypes.c_char_p]
    x11.XOpenDisplay.restype = ctypes.c_void_p
    x11.XInternAtom.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
    x11.XInternAtom.restype = ctypes.c_ulong
    x11.XSendEvent.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_int, ctypes.c_long, ctypes.POINTER(Event)]
    x11.XFlush.argtypes = [ctypes.c_void_p]
    x11.XCloseDisplay.argtypes = [ctypes.c_void_p]
    display = x11.XOpenDisplay(None)
    assert display, 'Cannot open the X11 test display'
    try:
        event = Event()
        event.message.type, event.message.send_event, event.message.format = 33, 1, 32
        event.message.display, event.message.window = display, int(window)
        event.message.message_type = x11.XInternAtom(display, b'WM_PROTOCOLS', 0)
        event.message.data[0] = x11.XInternAtom(display, b'WM_DELETE_WINDOW', 0)
        assert x11.XSendEvent(display, int(window), 0, 0, ctypes.byref(event)), 'Window close request failed'
        x11.XFlush(display)
    finally:
        x11.XCloseDisplay(display)


def run(app, output):
    output.mkdir(parents=True, exist_ok=True)
    profile = output / 'profile'
    for directory in ('home', 'xdg-data', 'xdg-config'):
        (output / directory).mkdir(parents=True, exist_ok=True)
    config = output / 'xdg-config' / 'CyRevision'
    config.mkdir(parents=True, exist_ok=True)
    (config / 'desktop-behavior.json').write_text(json.dumps(dict(
        LaunchAtLogin=False, StartHiddenAtLogin=False, CloseToTray=False, ShowTrayIcon=False)))
    (config / 'application-preferences.json').write_text(json.dumps(dict(
        SchemaVersion=2, CacheDirectory='', ThemePreset='mid-grey', ConfirmBeforeExit=False,
        AutomaticRepositoryRefresh=True, KeyboardShortcuts={})))
    environment = dict(os.environ, LIBGL_ALWAYS_SOFTWARE='1',
                       HOME=str(output / 'home'),
                       XDG_CONFIG_HOME=str(output / 'xdg-config'), XDG_DATA_HOME=str(output / 'xdg-data'))
    with (output / 'app.stdout.log').open('w') as stdout, (output / 'app.stderr.log').open('w') as stderr:
        process = subprocess.Popen([str(app), '--classic', '--profile-dir', str(profile), '--disable-update-check'],
                                   env=environment, stdout=stdout, stderr=stderr)
        try:
            deadline = time.monotonic() + 60
            while time.monotonic() < deadline:
                assert process.poll() is None, 'The installed Linux application exited before showing its window'
                windows = subprocess.run(['xdotool', 'search', '--onlyvisible', '--pid', str(process.pid), '--name', 'CyRevision'],
                                         capture_output=True, text=True)
                if windows.returncode == 0 and windows.stdout.strip():
                    window = windows.stdout.splitlines()[0]
                    break
                time.sleep(.2)
            else:
                raise AssertionError('The installed Linux application did not show its window')
            time.sleep(3)
            capture = output / 'cyrevision-linux.png'
            subprocess.run(['import', '-window', window, str(capture)], check=True, env=environment, timeout=25)
            dimensions = subprocess.check_output(['identify', '-format', '%w %h %k', str(capture)], text=True).split()
            width, height, colors = map(int, dimensions)
            assert width >= 600 and height >= 400 and colors > 32, 'The app capture is empty or too small'
            close_window(window)
            process.wait(timeout=25)
            assert process.returncode == 0, 'The installed application failed during normal window closure'
            (output / 'validation.json').write_text(json.dumps(dict(
                app=str(app), result='passed', width=width, height=height, colors=colors,
                visible=True, closed_normally=True), indent=2) + '\n')
            print('Linux Avalonia UI passed: installed app, private profile, real window/capture and normal close.', flush=True)
        finally:
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=10)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait(timeout=10)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--app', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    run(args.app.resolve(), args.output.resolve())
