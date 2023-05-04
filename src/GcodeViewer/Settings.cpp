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


void Settings::WriteJson()
{
	Json::Value root;
	for (auto iter = settings.begin(); iter != settings.end(); iter++)
	{
		root[(*iter).first] = Json::Value((*iter).second);
	}
	
	//解决中文输出乱码问题
	Json::StreamWriterBuilder builder;
	static Json::Value def = []() {
		Json::Value def;
		Json::StreamWriterBuilder::setDefaults(&def);
		def["emitUTF8"] = true;
		return def;
	}();

	builder.settings_ = def;
	const std::unique_ptr<Json::StreamWriter> writer(builder.newStreamWriter());


	ofstream os;
	os.open(param_filepath, ios::out);
	if (!os.is_open())
	{
		cout << "error open file" << endl;
	}
	//writer->write(root, &std::cout);     //输出至控制台
	writer->write(root, &os);
	os.close();
}

void Settings::ReadJson()
{
	Json::Reader reader;
	Json::Value root;

	ifstream in(param_filepath, ios::binary);

	if (!in.is_open())
	{
		cout << "Error opening file" << endl;
		return;
	}

	if (!reader.parse(in, root))
	{
		return;
	}

	if (!root.isObject())
	{
		return;
	}

	auto list = root.getMemberNames();
	for (auto iter = list.begin(); iter != list.end(); iter++)
	{
		auto key = (*iter).c_str();
		this->add(key, root[key].asString());
		switch (hash_compile_time(key))
		{
		case "filament_diameter"_hash:
			SetFilamentDiameter(stod(root[key].asString()));
			break;
		case "nozzle_diameter"_hash:
			SetNozzleDiameter(stod(root[key].asString()));
			break;
		case "extrude_scale"_hash:
			SetExtrudeScale(stod(root[key].asString()));
			break;
		case "retract_length"_hash:
			SetRetractLength(stod(root[key].asString()));
			break;
		case "nozzle_temperature"_hash:
			SetNozzleTemperature(stod(root[key].asString()));
			break;
		case "platform_temperature"_hash:
			SetPlatformTemperature(stod(root[key].asString()));
			break;
		case"curve_speed"_hash:
			SetCurveSpeed(stod(root[key].asString()));
			break;
		case "plane_speed"_hash:
			SetPlaneSpeed(stod(root[key].asString()));
			break;
		case "curve_thickness"_hash:
			SetCurveThickness(stod(root[key].asString()));
			break;
		case "plane_thickness"_hash:
			SetPlaneThickness(stod(root[key].asString()));
			break;
		case "max_degree"_hash:
			SetMaxDegree(stod(root[key].asString()));
			break;
		case "nozzle_fanspeed"_hash:
			SetNozzleFanSpeed(stod(root[key].asString()));
			break;
		case "platform_fanspeed"_hash:
			SetPlatformFanSpeed(stod(root[key].asString()));
			break;
		case "support_step"_hash:
			SetSupportStep(stod(root[key].asString()));
			break;
		default:
			break;
		}
	}

	//输出所有参数检查一下
	for (auto iter = settings.begin(); iter != settings.end(); iter++)
	{
		cout << (*iter).first << " " << (*iter).second << endl;
	}

}

void Settings::SetGcodeFilepath(string path)
{
	this->gcode_filepath = path;
	//this->add("filepath", path);
}

string Settings::GetGcodeFilepath()
{
	return this->gcode_filepath;
}

void Settings::SetParamFilepath(string path)
{
	this->param_filepath = path;
}

string Settings::GetParamFilepath()
{
	return this->param_filepath;
}

void Settings::SetFilamentDiameter(double diameter)
{
	this->filament_diameter = diameter;
	//this->add("filament_diameter", to_string(diameter));
}

double Settings::GetFilamentDiameter()
{
	return this->filament_diameter;
}



void Settings::SetNozzleDiameter(double diameter)
{
	this->nozzle_diameter = diameter;
	//this->add("nozzle_diameter", to_string(diameter));
}

double Settings::GetNozzleDiameter()
{
	return this->nozzle_diameter;
}

void Settings::SetExtrudeScale(double scale)
{
	this->extrude_scale = scale;
	//this->add("extrude_scale", to_string(scale));
}

double Settings::GetExtrudeScale()
{
	return this->extrude_scale;
}

void Settings::SetRetractLength(double length)
{
	this->retract_length = length;
	//this->add("retract_length", to_string(length));
}

double Settings::GetRetractLength()
{
	return this->retract_length;
}

void Settings::SetNozzleTemperature(unsigned int temperature)
{
	this->nozzle_temperature = temperature;
	//this->add("nozzle_temperature", to_string(temperature));
}

unsigned int Settings::GetNozzleTemperature()
{
	return this->nozzle_temperature;
}

void Settings::SetPlatformTemperature(unsigned int temperature)
{
	this->platform_temperature = temperature;
	//this->add("platform_temperature", to_string(temperature));
}

unsigned int Settings::GetPlatformTemperature()
{
	return this->platform_temperature;
}

void Settings::SetCurveSpeed(double speed)
{
	this->curve_speed = speed;
	//this->add("curve_speed", to_string(speed));
}

double Settings::GetCurveSpeed()
{
	return this->curve_speed;
}

void Settings::SetPlaneSpeed(double speed)
{
	this->plane_speed = speed;
	//this->add("plane_speed", to_string(speed));
}

double Settings::GetPlaneSpeed()
{
	return this->plane_speed;
}

void Settings::SetCurveThickness(double thickness)
{
	this->curve_thickness = thickness;
	//this->add("curve_thickness", to_string(thickness));
}

double Settings::GetCurveThickness()
{
	return this->curve_thickness;
}

void Settings::SetPlaneThickness(double thickness)
{
	this->plane_thickness = thickness;
	//this->add("plane_thickness", to_string(thickness));
}

double Settings::GetPlaneThickness()
{
	return this->plane_thickness;
}

void Settings::SetMaxDegree(double degree)
{
	this->max_degree = degree;
	//this->add("max_degree", to_string(degree));
}

double Settings::GetMaxDegree()
{
	return this->max_degree;
}

void Settings::SetNozzleFanSpeed(double input)
{
	this->nozzle_fanspeed = input / 100 * 255;
	//this->add("nozzle_fanspeed", to_string(input));
}

double Settings::GetNozzleFanSpeed()
{
	return this->nozzle_fanspeed;
}

void Settings::SetPlatformFanSpeed(double input)
{
	this->platform_fanspeed = input / 100 * 255;
	//this->add("platform_fanspeed", to_string(input));
}

double Settings::GetPlatformFanSpeed()
{
	return this->platform_fanspeed;
}

void Settings::SetSupportStep(double input)
{
	this->support_step = input;
	//this->add("support_step", to_string(input));
}

double Settings::GetSupportStep()
{
	this->support_step = 0;
	return this->support_step;
}

void Settings::SetEnableSlicer(bool flag)
{
	this->enableSlicer = flag;
}

bool Settings::GetEnableSlicer()
{
	return this->enableSlicer;
}

void Settings::SetEnablePlanner(bool flag)
{
	this->enablePlanner = flag;
}

bool Settings::GetEnablePlanner()
{
	return this->enablePlanner;
}

void Settings::SetEnableSupport(bool flag)
{
	this->enableSupport = flag;
}

bool Settings::GetEnableSupport()
{
	return this->enableSupport;
}

void Settings::SetEnableGcode(bool flag)
{
	this->enableGcode = flag;
}

bool Settings::GetEnableGcode()
{
	return this->enableGcode;
}

void Settings::SetEnableToolkit(bool flag)
{
	enableToolkit = flag;
}

bool Settings::GetEnableToolkit()
{
	return enableToolkit;
}

void Settings::SetEnableReload(bool flag)
{
	enableReload = flag;
}

bool Settings::GetEnableReload()
{
	return enableReload;
}

void Settings::SetEnableExecute(bool flag)
{
	enableExecute = flag;
}

bool Settings::GetEnableExecute()
{
	return enableExecute;
}

void Settings::SetEnableRecover(bool flag)
{
	enableRecover = flag;
}

bool Settings::GetEnableRecover()
{
	return enableRecover;
}

void Settings::SetAllFlagEnable(bool flag)
{
	enableSlicer = flag;
	enablePlanner = flag;
	enableSupport = flag;
	enableGcode = flag;
	enableToolkit = flag;
	enableExecute = true;
	enableRecover = false;
}

void Settings::OpenFileButtonDependency()
{
	SetAllFlagEnable(false);
	SetEnableToolkit(true);
	SetEnableSlicer(true);
	SetEnableReload(true);
}

void Settings::ClearPlatformDependency()
{
	SetAllFlagEnable(false);

}

void Settings::ReloadButtonDependency()
{
	SetAllFlagEnable(false);
	SetEnableToolkit(true);
	SetEnableSlicer(true);
}

void Settings::SliceExecutuButtonDependency()
{
	SetEnablePlanner(true);
	SetEnableRecover(true);
	SetEnableExecute(false);
	SetEnableToolkit(false);
}

void Settings::SliceRecoverButtonDependency()
{
	SetEnablePlanner(false);
	SetEnableRecover(false);
	SetEnableExecute(true);
	SetEnableToolkit(true);
}

void Settings::PathExecuteButtonDependency()
{
	SetEnableSlicer(false);
	SetEnableSupport(true);
	SetEnableRecover(true);
	SetEnableExecute(false);
}

void Settings::PathRecoverButtonDependency()
{
	SetEnableSlicer(true);
	SetEnableSupport(false);
	SetEnableRecover(false);
	SetEnableExecute(true);
}

void Settings::SupportExecuteButtonDependency()
{
	SetEnablePlanner(false);
	SetEnableGcode(true);
	SetEnableRecover(true);
	SetEnableExecute(false);
}

void Settings::SupportRecoverButtonDependency()
{
	SetEnablePlanner(true);
	SetEnableGcode(false);
	SetEnableRecover(false);
	SetEnableExecute(true);
}

void Settings::GcodeExecuteButtonDependency()
{
	SetEnableSupport(false);
	SetEnableRecover(true);
	SetEnableExecute(true);
}

void Settings::GcodeRecoverButtonDependency()
{
	SetEnableSupport(true);
	SetEnableRecover(false);
	SetEnableExecute(true);
}

