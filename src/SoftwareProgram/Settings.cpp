#include "Settings.h"

void Settings::add(const string& key, const string value)
{
	if (settings.find(key) != settings.end())
	{
		settings[key] = value;
	}
	else
	{
		settings.emplace(key, value);
	}
}

template<> string Settings::get<string>(const string& key) const
{
	if (settings.find(key) != settings.end())
	{
		return settings.at(key);
	}
	cout << "Could not find key" << endl;
	exit(2);
}

template<> double Settings::get<double>(const string& key) const
{
	return atof(get<string>(key).c_str());
}

template<> unsigned int Settings::get<unsigned int>(const string& key) const
{
	return atoi(get<string>(key).c_str());
}

template<> bool Settings::get<bool>(const string& key) const
{
	const string& value = get<string>(key);
	if (value == "on" || value == "yes" || value == "true" || value == "True")
	{
		return true;
	}
	const int num = atoi(value.c_str());
	return num != 0;
}

void Settings::SetGcodeFilepath(string path)
{
	this->gcode_filepath = path;
	this->add("filepath", path);
}

string Settings::GetGcodeFilepath()
{
	return this->gcode_filepath;
}

void Settings::SetFilamentDiameter(double diameter)
{
	this->filament_diameter = diameter;
	this->add("filament_diameter", to_string(diameter));
}

double Settings::GetFilamentDiameter()
{
	return this->filament_diameter;
}



void Settings::SetNozzleDiameter(double diameter)
{
	this->nozzle_diameter = diameter;
	this->add("nozzle_diameter", to_string(diameter));
}

double Settings::GetNozzleDiameter()
{
	return this->nozzle_diameter;
}

void Settings::SetExtrudeScale(double scale)
{
	this->extrude_scale = scale;
	this->add("extrude_scale", to_string(scale));
}

double Settings::GetExtrudeScale()
{
	return this->extrude_scale;
}

void Settings::SetRetractLength(double length)
{
	this->retract_length = length;
	this->add("retract_length", to_string(length));
}

double Settings::GetRetractLength()
{
	return this->retract_length;
}

void Settings::SetNozzleTemperature(unsigned int temperature)
{
	this->nozzle_temperature = temperature;
	this->add("nozzle_temperature", to_string(temperature));
}

unsigned int Settings::GetNozzleTemperature()
{
	return this->nozzle_temperature;
}

void Settings::SetPlatformTemperature(unsigned int temperature)
{
	this->platform_temperature = temperature;
	this->add("platform_temperature", to_string(temperature));
}

unsigned int Settings::GetPlatformTemperature()
{
	return this->platform_temperature;
}

void Settings::SetCurveSpeed(double speed)
{
	this->curve_speed = speed;
	this->add("nozzle_speed", to_string(speed));
}

double Settings::GetCurveSpeed()
{
	return this->curve_speed;
}

void Settings::SetPlaneSpeed(double speed)
{
	this->plane_speed = speed;
	this->add("platform_speed", to_string(speed));
}

double Settings::GetPlaneSpeed()
{
	return this->plane_speed;
}

void Settings::SetThickness(double thickness)
{
	this->curve_thickness = thickness;
	this->add("layer_height", to_string(thickness));
}

double Settings::GetThickness()
{
	return this->curve_thickness;
}

void Settings::SetMaxDegree(double degree)
{
	this->max_degree = degree;
	this->add("max_degree", to_string(degree));
}

double Settings::GetMaxDegree()
{
	return this->max_degree;
}

void Settings::SetSupportStep(double input)
{
	this->step = input;
}

double Settings::GetSupportStep()
{
	return this->step;
}
