class IndexCommand:
	def __init__(self, index):
		self.index = index


class CharacterModeCommand:
	def __init__(self, state):
		self.state = state


class BreakCommand:
	def __init__(self, time=0):
		self.time = time


class _Prosody:
	"""newValue is computed from the synth's current setting, as in NVDA"""
	setting = None
	synth = None

	def __init__(self, offset=0, multiplier=1):
		self.offset, self.multiplier = offset, multiplier

	@property
	def newValue(self):
		if self.offset == 0 and self.multiplier == 1:
			return getattr(_Prosody.synth, self.setting)
		return int(getattr(_Prosody.synth, self.setting) * self.multiplier + self.offset)


class PitchCommand(_Prosody):
	setting = "pitch"


class RateCommand(_Prosody):
	setting = "rate"


class VolumeCommand(_Prosody):
	setting = "volume"
