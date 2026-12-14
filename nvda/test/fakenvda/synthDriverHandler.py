from extensionPoints import Action
from autoSettingsUtils.driverSetting import NumericDriverSetting

synthIndexReached = Action()
synthDoneSpeaking = Action()


class VoiceInfo:
	def __init__(self, id, displayName, language=None):
		self.id, self.displayName, self.language = id, displayName, language


class _Meta(type):
	"""like NVDA's AutoPropertyObject: _get_x/_set_x become property x"""
	def __new__(m, name, bases, ns):
		cls = type.__new__(m, name, bases, ns)
		for k in dir(cls):
			if k.startswith("_get_"):
				n = k[5:]
				setattr(cls, n, property(getattr(cls, k), getattr(cls, "_set_" + n, None)))
		return cls


class SynthDriver(metaclass=_Meta):
	@classmethod
	def RateSetting(cls, minStep=1):
		return NumericDriverSetting("rate", "Rate")

	@classmethod
	def PitchSetting(cls, minStep=1):
		return NumericDriverSetting("pitch", "Pitch")

	@classmethod
	def InflectionSetting(cls, minStep=1):
		return NumericDriverSetting("inflection", "Inflection")

	@classmethod
	def VolumeSetting(cls, minStep=1):
		return NumericDriverSetting("volume", "Volume", defaultVal=100)

	def __init__(self):
		pass

	def terminate(self):
		pass

	def loadSettings(self, onlyChanged=False):
		for s in self.supportedSettings:
			setattr(self, s.id, s.defaultVal)
