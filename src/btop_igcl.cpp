#include <windows.h>
#include <Pdh.h>
#include <PdhMsg.h>
#pragma comment(lib, "Pdh.lib")

#include <memory>
#include <cstdio>
#ifdef IGCL_DEBUG
#define DBG(...) fprintf(stderr, __VA_ARGS__)
#else
#define DBG(...)
#endif

#include "btop_igcl.hpp"
#include "../include/igcl_api.h"

namespace Igcl {
	namespace {
		using InitFn = ctl_result_t (CTL_APICALL*)(ctl_init_args_t*, ctl_api_handle_t*);
		using EnumDevFn = ctl_result_t (CTL_APICALL*)(ctl_api_handle_t, uint32_t*, ctl_device_adapter_handle_t*);
		using DevPropFn = ctl_result_t (CTL_APICALL*)(ctl_device_adapter_handle_t, ctl_device_adapter_properties_t*);
		using EnumFreqFn = ctl_result_t (CTL_APICALL*)(ctl_device_adapter_handle_t, uint32_t*, ctl_freq_handle_t*);
		using FreqPropFn = ctl_result_t (CTL_APICALL*)(ctl_freq_handle_t, ctl_freq_properties_t*);
		using FreqStateFn = ctl_result_t (CTL_APICALL*)(ctl_freq_handle_t, ctl_freq_state_t*);
		using EnumTempFn = ctl_result_t (CTL_APICALL*)(ctl_device_adapter_handle_t, uint32_t*, ctl_temp_handle_t*);
		using TempPropFn = ctl_result_t (CTL_APICALL*)(ctl_temp_handle_t, ctl_temp_properties_t*);
		using TempStateFn = ctl_result_t (CTL_APICALL*)(ctl_temp_handle_t, double*);
		using TelemetryFn = ctl_result_t (CTL_APICALL*)(ctl_device_adapter_handle_t, ctl_power_telemetry_t*);

		struct Device {
			std::string name;
			ctl_device_adapter_handle_t handle = nullptr;
			ctl_freq_handle_t gpu_freq = nullptr;
			ctl_temp_handle_t gpu_temp = nullptr;
		};

		struct State {
			bool tried = false, ok = false;
			HMODULE lib = nullptr;
			ctl_api_handle_t api = nullptr;
			std::vector<Device> devices;
			FreqStateFn freq_state = nullptr;
			TempStateFn temp_state = nullptr;
			TelemetryFn telemetry = nullptr;
		};

		State st;

		template<class T> T sym(const char* name) { return reinterpret_cast<T>(GetProcAddress(st.lib, name)); }

		void init() {
			st.tried = true;
			st.lib = LoadLibraryExW(L"ControlLib.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
			if (not st.lib) return;
			auto ctl_init = sym<InitFn>("ctlInit");
			auto enum_dev = sym<EnumDevFn>("ctlEnumerateDevices");
			auto dev_prop = sym<DevPropFn>("ctlGetDeviceProperties");
			auto enum_freq = sym<EnumFreqFn>("ctlEnumFrequencyDomains");
			auto freq_prop = sym<FreqPropFn>("ctlFrequencyGetProperties");
			auto enum_temp = sym<EnumTempFn>("ctlEnumTemperatureSensors");
			auto temp_prop = sym<TempPropFn>("ctlTemperatureGetProperties");
			st.freq_state = sym<FreqStateFn>("ctlFrequencyGetState");
			st.temp_state = sym<TempStateFn>("ctlTemperatureGetState");
			st.telemetry = sym<TelemetryFn>("ctlPowerTelemetryGet");
			if (not (ctl_init and enum_dev and dev_prop and enum_freq and freq_prop and enum_temp and temp_prop
				and st.freq_state and st.temp_state)) return;

			ctl_init_args_t args{};
			args.Size = sizeof(args);
			args.Version = 0;
			args.flags = CTL_INIT_FLAG_USE_LEVEL_ZERO; //? Sysman (clocks, temperatures) goes through Level Zero
			args.AppVersion = CTL_MAKE_VERSION(CTL_IMPL_MAJOR_VERSION, CTL_IMPL_MINOR_VERSION);
			if (ctl_init(&args, &st.api) != CTL_RESULT_SUCCESS or not st.api) return;

			uint32_t count = 0;
			if (enum_dev(st.api, &count, nullptr) != CTL_RESULT_SUCCESS or count == 0) return;
			std::vector<ctl_device_adapter_handle_t> handles(count);
			if (enum_dev(st.api, &count, handles.data()) != CTL_RESULT_SUCCESS) return;
			handles.resize(count);

			for (auto h : handles) {
				LUID luid{};
				ctl_device_adapter_properties_t props{};
				props.Size = sizeof(props);
				props.Version = 2;
				props.pDeviceID = &luid;
				props.device_id_size = sizeof(luid);
				if (dev_prop(h, &props) != CTL_RESULT_SUCCESS or props.pci_vendor_id != 0x8086) continue;

				Device dev;
				dev.name = props.name;
				dev.handle = h;

				uint32_t n = 0;
				{ auto r = enum_freq(h, &n, nullptr); DBG("enum_freq r=0x%x n=%u\n", (unsigned)r, n); }
				if (n > 0) {
					std::vector<ctl_freq_handle_t> fh(n);
					if (enum_freq(h, &n, fh.data()) == CTL_RESULT_SUCCESS) {
						for (uint32_t i = 0; i < n; i++) {
							ctl_freq_properties_t fp{};
							fp.Size = sizeof(fp);
							auto fr = freq_prop(fh[i], &fp); DBG("freq_prop[%u] r=0x%x type=%d\n", i, (unsigned)fr, (int)fp.type);
							if (fr == CTL_RESULT_SUCCESS and fp.type == CTL_FREQ_DOMAIN_GPU) {
								dev.gpu_freq = fh[i];
								break;
							}
						}
					}
				}
				n = 0;
				{ auto r = enum_temp(h, &n, nullptr); DBG("enum_temp r=0x%x n=%u\n", (unsigned)r, n); }
				if (n > 0) {
					std::vector<ctl_temp_handle_t> th(n);
					if (enum_temp(h, &n, th.data()) == CTL_RESULT_SUCCESS) {
						for (uint32_t i = 0; i < n; i++) {
							ctl_temp_properties_t tp{};
							tp.Size = sizeof(tp);
							auto tr = temp_prop(th[i], &tp); DBG("temp_prop[%u] r=0x%x type=%d\n", i, (unsigned)tr, (int)tp.type);
							if (tr == CTL_RESULT_SUCCESS and tp.type == CTL_TEMP_SENSORS_GPU) {
								dev.gpu_temp = th[i];
								break;
							}
						}
					}
				}
				st.devices.push_back(std::move(dev));
			}
			st.ok = not st.devices.empty();
		}

		//? SEH wrappers live in their own functions because __try cannot be mixed with C++ object unwinding.
		void safe_init() {
			__try { init(); } __except (EXCEPTION_EXECUTE_HANDLER) { st.ok = false; }
		}

		void safe_read(const Device& dev, double& clock, double& temp) {
			__try {
				if (dev.gpu_freq) {
					ctl_freq_state_t fs{};
					fs.Size = sizeof(fs);
					auto fr = st.freq_state(dev.gpu_freq, &fs); DBG("freq_state r=0x%x actual=%f req=%f\n",(unsigned)fr,fs.actual,fs.request);
					if (fr == CTL_RESULT_SUCCESS and fs.actual > 0) clock = fs.actual;
				}
				if (dev.gpu_temp) {
					double t = 0;
					auto tr = st.temp_state(dev.gpu_temp, &t); DBG("temp_state r=0x%x t=%f\n",(unsigned)tr,t);
					if (tr == CTL_RESULT_SUCCESS and t > 0) temp = t;
				}
				//? Integrated GPUs have no sensor handle, but may report temperature through power telemetry
				if (temp < 0 and st.telemetry) {
					ctl_power_telemetry_t pt{};
					pt.Size = sizeof(pt);
					auto pr = st.telemetry(dev.handle, &pt);
					DBG("telemetry r=0x%x temp sup=%d type=%d val=%f clk sup=%d\n", (unsigned)pr, pt.gpuCurrentTemperature.bSupported, (int)pt.gpuCurrentTemperature.type, pt.gpuCurrentTemperature.value.datadouble, pt.gpuCurrentClockFrequency.bSupported);
					if (pr == CTL_RESULT_SUCCESS and pt.gpuCurrentTemperature.bSupported and pt.gpuCurrentTemperature.type == CTL_DATA_TYPE_DOUBLE
						and pt.gpuCurrentTemperature.value.datadouble > 0) temp = pt.gpuCurrentTemperature.value.datadouble;
				}
			} __except (EXCEPTION_EXECUTE_HANDLER) { }
		}
	}

	std::vector<Reading> query() {
		if (not st.tried) safe_init();
		std::vector<Reading> out;
		if (not st.ok) return out;
		for (const auto& dev : st.devices) {
			Reading r;
			r.name = dev.name;
			safe_read(dev, r.clock_mhz, r.temp_c);
			out.push_back(std::move(r));
		}
		return out;
	}

	double thermal_zone_temp() {
		static PDH_HQUERY query = nullptr;
		static PDH_HCOUNTER counter = nullptr;
		static bool tried = false;
		if (not tried) {
			tried = true;
			if (PdhOpenQueryW(nullptr, 0, &query) != ERROR_SUCCESS
				or PdhAddEnglishCounterW(query, L"\\Thermal Zone Information(*)\\Temperature", 0, &counter) != ERROR_SUCCESS) {
				if (query) PdhCloseQuery(query);
				query = nullptr;
				counter = nullptr;
			}
		}
		if (not counter or PdhCollectQueryData(query) != ERROR_SUCCESS) return -1;
		DWORD bytes = 0, items = 0;
		if (PdhGetFormattedCounterArrayW(counter, PDH_FMT_DOUBLE, &bytes, &items, nullptr) != PDH_MORE_DATA or bytes == 0) return -1;
		std::vector<char> buf(bytes);
		auto* values = reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(buf.data());
		if (PdhGetFormattedCounterArrayW(counter, PDH_FMT_DOUBLE, &bytes, &items, values) != ERROR_SUCCESS) return -1;
		double best = -1;
		for (DWORD i = 0; i < items; i++) {
			const double celsius = values[i].FmtValue.doubleValue - 273.15; //? Counter is reported in Kelvin
			if (values[i].FmtValue.CStatus == ERROR_SUCCESS and celsius > 0 and celsius < 150 and celsius > best) best = celsius;
		}
		return best;
	}

	double cpu_clock_mhz() {
		static PDH_HQUERY query = nullptr;
		static PDH_HCOUNTER base = nullptr, perf = nullptr;
		static bool tried = false;
		if (not tried) {
			tried = true;
			if (PdhOpenQueryW(nullptr, 0, &query) != ERROR_SUCCESS
				or PdhAddEnglishCounterW(query, L"\\Processor Information(_Total)\\Processor Frequency", 0, &base) != ERROR_SUCCESS) {
				if (query) PdhCloseQuery(query);
				query = nullptr;
				base = nullptr;
			}
			else if (PdhAddEnglishCounterW(query, L"\\Processor Information(_Total)\\% Processor Performance", 0, &perf) != ERROR_SUCCESS)
				perf = nullptr;
		}
		if (not base or PdhCollectQueryData(query) != ERROR_SUCCESS) return -1;
		PDH_FMT_COUNTERVALUE value;
		if (PdhGetFormattedCounterValue(base, PDH_FMT_DOUBLE, nullptr, &value) != ERROR_SUCCESS or value.CStatus != ERROR_SUCCESS) return -1;
		double mhz = value.doubleValue;
		if (perf and PdhGetFormattedCounterValue(perf, PDH_FMT_DOUBLE, nullptr, &value) == ERROR_SUCCESS and value.CStatus == ERROR_SUCCESS and value.doubleValue > 0)
			mhz *= value.doubleValue / 100.0;
		return mhz > 0 ? mhz : -1;
	}
}
