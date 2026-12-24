#pragma once

#include <string>
#include <vector>

//* Intel Graphics Control Library (IGCL) reader.
//* Reads GPU core clock and temperature for Intel Arc / Xe graphics (including integrated GPUs) through
//* ControlLib.dll, which ships with the Intel graphics driver. It is loaded at runtime, so it is optional.
namespace Igcl {
	struct Reading {
		std::string name;
		double clock_mhz = -1;  //? < 0 when not available
		double temp_c = -1;     //? < 0 when not available
	};

	//* Query all Intel adapters. Returns an empty vector if the library or an Intel driver is not present.
	//* Not thread safe, call from a single thread.
	std::vector<Reading> query();

	//* Hottest ACPI thermal zone in degrees Celsius, or < 0 if unavailable. Used as an approximation of the SoC
	//* temperature for integrated GPUs that expose no sensor of their own.
	double thermal_zone_temp();

	//* Effective overall cpu clock in MHz (nominal frequency scaled by the performance counter), or < 0 if unavailable.
	//* Fallback for when Libre Hardware Monitor reports no clock for a processor.
	double cpu_clock_mhz();
}
