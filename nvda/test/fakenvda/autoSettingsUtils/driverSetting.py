class DriverSetting:
	def __init__(self, id, displayNameWithAccelerator, availableInSettingsRing=False, defaultVal=None, **kw):
		self.id = id
		self.displayName = displayNameWithAccelerator
		self.defaultVal = defaultVal


class NumericDriverSetting(DriverSetting):
	def __init__(self, id, displayNameWithAccelerator, availableInSettingsRing=False, defaultVal=50, **kw):
		DriverSetting.__init__(self, id, displayNameWithAccelerator, availableInSettingsRing, defaultVal)


class BooleanDriverSetting(DriverSetting):
	def __init__(self, id, displayNameWithAccelerator, availableInSettingsRing=False, defaultVal=False, **kw):
		DriverSetting.__init__(self, id, displayNameWithAccelerator, availableInSettingsRing, defaultVal)
