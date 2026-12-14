# BeSTspeech synthesizer driver for NVDA.
# Speech engine: portable C reimplementation of BeSTspeech (B32_TTS.DLL, 1995),
# loaded from lib/x86/bestspeech.dll (32-bit NVDA) or lib/x64/bestspeech.dll
# (64-bit NVDA).  Written for Python 3.7 (NVDA 2023.x, 32-bit) through
# Python 3.13 (NVDA 2026.x, 64-bit).

import ctypes
import os
import queue
import re
import threading
import unicodedata
from collections import OrderedDict

import config
import nvwave
from logHandler import log
from synthDriverHandler import SynthDriver as BaseSynthDriver, synthIndexReached, synthDoneSpeaking
from speech.commands import (
	IndexCommand,
	CharacterModeCommand,
	BreakCommand,
	PitchCommand,
	RateCommand,
)

try:
	from autoSettingsUtils.driverSetting import DriverSetting, NumericDriverSetting, BooleanDriverSetting
	from autoSettingsUtils.utils import StringParameterInfo
except ImportError:  # older NVDA
	from driverHandler import DriverSetting, NumericDriverSetting, BooleanDriverSetting, StringParameterInfo

try:
	import addonHandler
	addonHandler.initTranslation()
except Exception:
	pass
try:
	_
except NameError:
	def _(s):
		return s

SAMPLE_RATE = 11025

# Engine defaults: rate ~r0, base pitch 80 Hz (~f80), inflection ~h0
# (top of the pitch range at twice the base pitch), head size 1,
# excitation 3, unvoiced gain ~u0.
DEFAULT_PITCH_HZ = 80
MIN_PITCH_HZ = 43        # the engine ignores ~f values outside 43..600
MAX_PITCH_HZ = 320

# Speaking rate: ~r scales the segment durations by (100 + r) / 100, but
# short segments are not made shorter than a minimum, so the speed levels
# off.  Measured: duration of a test text relative to ~r0 for some ~r values.
_RATE_TABLE = (  # (~r value, relative duration)
	(200, 2.745), (100, 1.899), (50, 1.433), (0, 1.0), (-25, 0.781),
	(-50, 0.573), (-70, 0.443), (-80, 0.379),
)
MIN_SPEED = 1 / _RATE_TABLE[0][1]   # at rate 0
MAX_SPEED = 1 / _RATE_TABLE[-1][1]  # at rate 100; the engine is no faster

AUDIO_CALLBACK = ctypes.CFUNCTYPE(
	ctypes.c_int, ctypes.c_void_p, ctypes.POINTER(ctypes.c_short), ctypes.c_int, ctypes.c_int)

_dll = None


def _loadDll():
	global _dll
	if _dll is not None:
		return _dll
	arch = "x64" if ctypes.sizeof(ctypes.c_void_p) == 8 else "x86"
	path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "lib", arch, "bestspeech.dll")
	dll = ctypes.CDLL(path)
	dll.bnv_version.restype = ctypes.c_int
	dll.bnv_version.argtypes = []
	if dll.bnv_version() < 0x0100:
		raise RuntimeError("bestspeech.dll is too old")
	dll.bnv_open.restype = ctypes.c_void_p
	dll.bnv_open.argtypes = []
	dll.bnv_close.restype = None
	dll.bnv_close.argtypes = [ctypes.c_void_p]
	dll.bnv_abort.restype = None
	dll.bnv_abort.argtypes = [ctypes.c_void_p]
	dll.bnv_speak.restype = ctypes.c_int
	dll.bnv_speak.argtypes = [
		ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int, AUDIO_CALLBACK, ctypes.c_void_p]
	dll.bnv_engine_version.restype = ctypes.c_char_p
	dll.bnv_engine_version.argtypes = []
	_dll = dll
	return dll


def _outputDevice():
	try:
		return config.conf["audio"]["outputDevice"]
	except KeyError:
		return config.conf["speech"]["outputDevice"]


# ---------------------------------------------------------------------------
# value mappings between NVDA percentages and engine units

def _clamp(v, lo, hi):
	return lo if v < lo else hi if v > hi else v


def _speedToR(speed):
	"""~r value for a speed relative to the engine default (1.0)."""
	dur = 1.0 / speed
	t = _RATE_TABLE
	if dur >= t[0][1]:
		return t[0][0]
	for (r1, d1), (r2, d2) in zip(t, t[1:]):
		if d2 <= dur <= d1:
			return int(round(r1 + (r2 - r1) * (d1 - dur) / (d1 - d2)))
	return t[-1][0]


def _rateToR(p):
	"""NVDA rate 0..100 -> ~r: 50 is the engine's default speed; the speed
	grows exponentially from MIN_SPEED at 0 to MAX_SPEED at 100."""
	p = _clamp(p, 0, 100)
	if p <= 50:
		speed = MIN_SPEED ** ((50 - p) / 50.0)
	else:
		speed = MAX_SPEED ** ((p - 50) / 50.0)
	return _speedToR(speed)


def _pitchToHz(p):
	"""NVDA pitch 0..100 -> base pitch in Hz: 50 is the engine default
	(80 Hz); 25 steps per octave upwards, down to 43 Hz at 0."""
	p = _clamp(p, 0, 100)
	if p >= 50:
		hz = DEFAULT_PITCH_HZ * 2 ** ((p - 50) / 25.0)
	else:
		hz = DEFAULT_PITCH_HZ * (float(MIN_PITCH_HZ) / DEFAULT_PITCH_HZ) ** ((50 - p) / 50.0)
	return int(_clamp(round(hz), MIN_PITCH_HZ, 600))


def _inflectionToH(p):
	"""NVDA inflection 0..100 -> ~h: the top of the pitch range is
	(200 + h) % of the base pitch.  0: flat (h -100), 50: engine default
	(h 0), 100: h 150."""
	p = _clamp(p, 0, 100)
	if p <= 50:
		return int(round((p - 50) * 2))
	return int(round((p - 50) * 3))


def _unvoicedToU(p):
	"""unvoiced volume 0..100 -> ~u (about 0.75 dB per step): 50 is the
	engine default (0), 0 is -70 (nearly silent), 100 is +20."""
	p = _clamp(p, 0, 100)
	if p <= 50:
		return int(round((p - 50) * 1.4))
	return int(round((p - 50) * 0.4))


# ---------------------------------------------------------------------------
# text

# characters the engine cannot read, mapped to ASCII
_PUNCT_MAP = {
	"‘": "'", "’": "'", "‚": "'", "‛": "'", "′": "'",
	"“": '"', "”": '"', "„": '"', "″": '"', "«": '"', "»": '"',
	"–": "-", "—": " - ", "―": " - ", "−": "-", "‐": "-", "‑": "-",
	"…": "...", " ": " ", " ": " ", " ": " ", " ": " ", " ": " ",
	"•": " ", "·": " ",
}

# engine commands (~x...]) are skipped when looking for numbers or words
_NUMBER_RE = re.compile(r"~[^\]]*\]|\b\d{5,}\b")
_WORD_START_RE = re.compile(r"~[^\]]*\]|([A-Za-z0-9])")
_TILDE = " tilde "


def _encodeText(text, allowCommands=False):
	"""Unicode -> text the engine reads (ASCII; accents removed).  Unless
	allowCommands, '~' (the engine's command character) is spoken as a
	word, so that text cannot contain engine commands."""
	out = []
	for ch in text:
		if ch in _PUNCT_MAP:
			out.append(_PUNCT_MAP[ch])
			continue
		o = ord(ch)
		if o < 0x20 or o == 0x7f:
			out.append(" ")
		elif o < 0x7f:
			out.append(ch)
		else:
			base = "".join(c for c in unicodedata.normalize("NFKD", ch) if 0x20 <= ord(c) < 0x7f)
			out.append(base if base else " ")
	s = "".join(out)
	if not allowCommands:
		s = s.replace("~", _TILDE)
	return s


def _groupNumbers(text):
	"""'Number processing': long digit runs get thousands separators, so the
	engine reads them as numbers rather than digit by digit."""
	def group(m):
		t = m.group(0)
		return t if t.startswith("~") else format(int(t), ",")
	return _NUMBER_RE.sub(group, text)


def _wordStart(s):
	"""offset of the first letter or digit of s outside engine commands"""
	for m in _WORD_START_RE.finditer(s):
		if m.group(1):
			return m.start(1)
	return -1


class _Utterance(object):
	"""Engine text of one utterance, with its index marks."""
	def __init__(self, prefix):
		self.parts = [prefix]
		self.groups = []        # mark value k -> NVDA indexes reported there
		self.pending = []       # indexes waiting for the next word
		self.hasText = False

	def addText(self, s):
		"""s: engine text (may contain our own commands, none from the user
		unless allowed).  Pending indexes become a mark right before the
		first letter or digit of s, where it does not change the speech."""
		if self.pending:
			at = _wordStart(s)
			if at >= 0:
				k = len(self.groups)
				self.groups.append(self.pending)
				self.pending = []
				s = "%s~i%d]%s" % (s[:at], k, s[at:])
		self.parts.append(s)
		if s.strip():
			self.hasText = True

	def addCommand(self, cmd):
		self.parts.append(cmd)

	def text(self):
		return " ".join(self.parts) + " ~|"


class SynthDriver(BaseSynthDriver):
	name = "bestspeech"
	# Translators: name of the synthesizer in the synthesizer selection dialog
	description = _("BeSTspeech")

	supportedSettings = (
		BaseSynthDriver.RateSetting(),
		BaseSynthDriver.PitchSetting(),
		BaseSynthDriver.InflectionSetting(),
		BaseSynthDriver.VolumeSetting(),
		# Translators: a setting in the voice settings panel
		DriverSetting("headsize", _("&Head size"), availableInSettingsRing=True, defaultVal="1"),
		# Translators: a setting in the voice settings panel
		DriverSetting("excitation", _("E&xcitation"), availableInSettingsRing=True, defaultVal="3"),
		# Translators: a setting in the voice settings panel
		NumericDriverSetting("unvoicedVolume", _("&Unvoiced volume"), availableInSettingsRing=True, defaultVal=50),
		# Translators: a checkbox in the voice settings panel
		BooleanDriverSetting("abbreviations", _("Expand &abbreviations"), availableInSettingsRing=False, defaultVal=True),
		# Translators: a checkbox in the voice settings panel
		BooleanDriverSetting("phrasePrediction", _("&Phrase prediction"), availableInSettingsRing=False, defaultVal=True),
		# Translators: a checkbox in the voice settings panel
		BooleanDriverSetting("numberProcessing", _("Group long &numbers"), availableInSettingsRing=False, defaultVal=False),
		# Translators: a checkbox in the voice settings panel
		BooleanDriverSetting("embeddedCommands", _("Allow &embedded commands"), availableInSettingsRing=False, defaultVal=False),
	)
	supportedCommands = {
		IndexCommand,
		CharacterModeCommand,
		BreakCommand,
		PitchCommand,
		RateCommand,
	}
	supportedNotifications = {synthIndexReached, synthDoneSpeaking}

	@classmethod
	def check(cls):
		try:
			_loadDll()
			return True
		except Exception:
			log.debugWarning("BeSTspeech engine DLL could not be loaded", exc_info=True)
			return False

	def __init__(self):
		super(SynthDriver, self).__init__()
		self._dll = _loadDll()
		self._handle = self._dll.bnv_open()
		if not self._handle:
			raise RuntimeError("bnv_open failed")
		self._rate = 50
		self._pitch = 50
		self._inflection = 50
		self._volume = 100
		self._headsize = "1"
		self._excitation = "3"
		self._unvoiced = 50
		self._abbreviations = True
		self._phrasePrediction = True
		self._numberProcessing = False
		self._embedded = False
		self._generation = 0          # incremented by cancel()
		self._job = None
		self._groups = []             # marks of the utterance being spoken
		self._pending = None          # last audio block not yet fed
		self._player = nvwave.WavePlayer(
			channels=1,
			samplesPerSec=SAMPLE_RATE,
			bitsPerSample=16,
			outputDevice=_outputDevice(),
		)
		self._queue = queue.Queue()
		self._callback = AUDIO_CALLBACK(self._onAudio)   # keep a reference
		self._thread = threading.Thread(target=self._worker, name="BeSTspeech speech")
		self._thread.daemon = True
		self._thread.start()

	def terminate(self):
		self.cancel()
		self._queue.put(None)
		self._thread.join(5)
		if not self._thread.is_alive() and self._handle:
			self._dll.bnv_close(self._handle)
			self._handle = None
		try:
			self._player.close()
		except Exception:
			pass
		super(SynthDriver, self).terminate()

	# ------------------------------------------------------------------
	# speech

	def _prefix(self, rate, pitch, charMode):
		"""engine commands that set up an utterance (the engine is reset to
		its defaults before each one)"""
		cmds = [
			"~r%d]" % _rateToR(rate),
			"~e%d]" % int(self._excitation),
			"~v%d]" % int(self._headsize),
			self._pitchCommands(pitch),
			"~u%d]" % _unvoicedToU(self._unvoiced),
			"~n10,%d]" % (0 if self._abbreviations else 1),
			"~~1,%d]" % (0 if self._phrasePrediction else 1),
		]
		if charMode:
			cmds.append("~n1,1]")
		return "".join(cmds)

	def _pitchCommands(self, pitch):
		# ~f resets the inflection, so ~h always follows it
		return "~f%d]~h%d]" % (_pitchToHz(pitch), _inflectionToH(self._inflection))

	def speak(self, speechSequence):
		rate = self._rate
		pitch = self._pitch
		volume = self._volume
		embedded = self._embedded
		charMode = False
		items = []       # ("utt", _Utterance, volume), ("index", n), ("break", ms)
		utt = [None]

		def current():
			if utt[0] is None:
				utt[0] = _Utterance(self._prefix(rate, pitch, charMode))
			return utt[0]

		def close():
			u = utt[0]
			utt[0] = None
			if u is None:
				return
			if u.hasText:
				items.append(("utt", u, volume))
			else:
				for group in u.groups:
					items.extend(("index", i) for i in group)
			items.extend(("index", i) for i in u.pending)

		for item in speechSequence:
			if isinstance(item, str):
				s = _encodeText(item, embedded)
				if self._numberProcessing:
					s = _groupNumbers(s)
				if not s.strip():
					continue
				if charMode and not embedded and _TILDE in s:
					# spell the word "tilde" as a word, not letter by letter
					s = s.replace(_TILDE, " ~n1,0]%s~n1,1] " % _TILDE)
				current().addText(s)
			elif isinstance(item, IndexCommand):
				if utt[0] is None:
					items.append(("index", item.index))
				else:
					utt[0].pending.append(item.index)
			elif isinstance(item, CharacterModeCommand):
				if bool(item.state) != charMode:
					charMode = bool(item.state)
					if utt[0] is not None:
						utt[0].addCommand("~n1,1]" if charMode else "~n1,0]")
			elif isinstance(item, PitchCommand):
				newPitch = _clamp(int(round(item.newValue)), 0, 100)
				if newPitch != pitch:
					pitch = newPitch
					if utt[0] is not None:
						utt[0].addCommand(self._pitchCommands(pitch))
			elif isinstance(item, RateCommand):
				newRate = _clamp(int(round(item.newValue)), 0, 100)
				if newRate != rate:
					rate = newRate
					if utt[0] is not None:
						utt[0].addCommand("~r%d]" % _rateToR(rate))
			elif isinstance(item, BreakCommand):
				close()
				items.append(("break", item.time))
		close()
		self._queue.put((items, self._generation))

	def cancel(self):
		self._generation += 1
		# drop jobs that have not started
		try:
			while True:
				job = self._queue.get_nowait()
				if job is None:
					self._queue.put(None)
					break
		except queue.Empty:
			pass
		if self._handle:
			self._dll.bnv_abort(self._handle)
		self._player.stop()

	def pause(self, switch):
		self._player.pause(switch)

	# ------------------------------------------------------------------
	# worker thread

	def _cancelled(self, generation):
		return generation != self._generation

	def _notifier(self, indexes):
		def notify():
			for i in indexes:
				synthIndexReached.notify(synth=self, index=i)
		return notify

	def _feedPending(self, onDone=None):
		data = self._pending
		self._pending = None
		if data is None:
			if onDone is None:
				return
			data = b"\0\0\0\0"   # two silent samples to carry the callback
		self._player.feed(data, onDone=onDone)

	def _onAudio(self, user, samples, count, mark):
		generation = self._job
		if self._cancelled(generation):
			return 1
		if count > 0:
			data = ctypes.string_at(samples, count * 2)
			# keep one block back, so that an index can be attached to its end
			self._feedPending()
			self._pending = data
		elif 0 <= mark < len(self._groups):
			self._feedPending(onDone=self._notifier(self._groups[mark]))
		return 1 if self._cancelled(generation) else 0

	def _speakUtterance(self, generation, utt, volume):
		text = utt.text().encode("ascii", "replace")
		self._groups = utt.groups
		if self._cancelled(generation):
			return
		rc = self._dll.bnv_speak(self._handle, text, volume, self._callback, None)
		if rc:
			log.debugWarning("BeSTspeech: bnv_speak returned %d" % rc)

	def _worker(self):
		while True:
			job = self._queue.get()
			if job is None:
				break
			items, generation = job
			self._job = generation
			self._pending = None
			try:
				for item in items:
					if self._cancelled(generation):
						break
					kind = item[0]
					if kind == "utt":
						self._speakUtterance(generation, item[1], item[2])
					elif kind == "index":
						self._feedPending(onDone=self._notifier([item[1]]))
					elif kind == "break":
						self._feedPending()
						self._pending = b"\0\0" * int(SAMPLE_RATE * item[1] / 1000)
				if not self._cancelled(generation):
					self._feedPending()
					self._player.idle()
				self._pending = None
				if not self._cancelled(generation):
					synthDoneSpeaking.notify(synth=self)
			except Exception:
				log.error("BeSTspeech speech thread", exc_info=True)

	# ------------------------------------------------------------------
	# settings

	def _get_rate(self):
		return self._rate

	def _set_rate(self, value):
		self._rate = _clamp(int(value), 0, 100)

	def _get_pitch(self):
		return self._pitch

	def _set_pitch(self, value):
		self._pitch = _clamp(int(value), 0, 100)

	def _get_inflection(self):
		return self._inflection

	def _set_inflection(self, value):
		self._inflection = _clamp(int(value), 0, 100)

	def _get_volume(self):
		return self._volume

	def _set_volume(self, value):
		self._volume = _clamp(int(value), 0, 100)

	def _get_headsize(self):
		return self._headsize

	def _set_headsize(self, value):
		if str(value) in self._get_availableHeadsizes():
			self._headsize = str(value)

	def _get_availableHeadsizes(self):
		return OrderedDict((str(i), StringParameterInfo(str(i), str(i))) for i in range(1, 7))

	def _get_excitation(self):
		return self._excitation

	def _set_excitation(self, value):
		if str(value) in self._get_availableExcitations():
			self._excitation = str(value)

	def _get_availableExcitations(self):
		return OrderedDict((str(i), StringParameterInfo(str(i), str(i))) for i in range(1, 8))

	def _get_unvoicedVolume(self):
		return self._unvoiced

	def _set_unvoicedVolume(self, value):
		self._unvoiced = _clamp(int(value), 0, 100)

	def _get_abbreviations(self):
		return self._abbreviations

	def _set_abbreviations(self, value):
		self._abbreviations = bool(value)

	def _get_phrasePrediction(self):
		return self._phrasePrediction

	def _set_phrasePrediction(self, value):
		self._phrasePrediction = bool(value)

	def _get_numberProcessing(self):
		return self._numberProcessing

	def _set_numberProcessing(self, value):
		self._numberProcessing = bool(value)

	def _get_embeddedCommands(self):
		return self._embedded

	def _set_embeddedCommands(self, value):
		self._embedded = bool(value)
