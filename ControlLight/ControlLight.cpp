// ControlLight.cpp : Defines the entry point for the application.
//

//#include "std.h"
#include "ControlAPI.h"
#include "std.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <thread>
#include <cstdio>
#include <bitset>

#ifdef _WIN32
#include <conio.h>
#else
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>
#endif


using namespace std;

#ifdef _WIN32
bool ConsoleKeyPressed() {
	if (_kbhit()) {
		_getch();
		return true;
	}
	return false;
}
#else
bool ConsoleKeyPressed() {
	termios oldTerminalSettings;
	if (tcgetattr(STDIN_FILENO, &oldTerminalSettings) != 0) {
		return false;
	}

	termios newTerminalSettings = oldTerminalSettings;
	newTerminalSettings.c_lflag &= ~(ICANON | ECHO);
	if (tcsetattr(STDIN_FILENO, TCSANOW, &newTerminalSettings) != 0) {
		return false;
	}

	fd_set readFileDescriptors;
	FD_ZERO(&readFileDescriptors);
	FD_SET(STDIN_FILENO, &readFileDescriptors);
	timeval timeout = { 0, 0 };
	int selected = select(STDIN_FILENO + 1, &readFileDescriptors, nullptr, nullptr, &timeout);

	if (selected > 0) {
		char key;
		(void)read(STDIN_FILENO, &key, 1);
	}

	tcsetattr(STDIN_FILENO, TCSANOW, &oldTerminalSettings);
	return selected > 0;
}
#endif

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

#ifdef WIN32
#define ConfigFileName "..\\..\\..\\ControlHardwareConfig.json"
#else
#define ConfigFileName "./ControlHardwareConfig.json"
#endif


#if !defined(BUILDING_DLL) && defined(USING_DLL)

//if you use Namespace CLA, you need to put CLA:: in front of all DLL function names; you can then remove the CLA_ prefix from all functions



#ifdef THROW_EXCEPTIONS

#ifdef API_CLASS

ControlLight_API CLA;


bool LoadControlHardwareInterface() {
	bool ControlHardwareInterfaceLoadedSuccessfully = false;
	try {
		bool success = true;
		try { CLA.LoadFromJSONFile(ConfigFileName); }
		catch (...) {
			success = false;
		}
		CLA.Initialize();
		bool ready = true;
		try { CLA.IsReady(); }
		catch (...) { ready = false; }
		if (ready) {
			if (!success) {
				ControlMessageBox("Warning: Loading of hardware configuration file worked only partially.");
			}
			ControlHardwareInterfaceLoadedSuccessfully = true;
			//AddErrorMessage("Hardware configuration file loaded");
		}
		else {
			if (success) {
				AddErrorMessage("Warning: Hardware configuration file did not contain a sequencer with ID=0.");
			}
		}
	}
	catch (const CLA_Exception& e) {
		ControlMessageBox(e.what());
	}
	catch (...) {
		ControlMessageBox("Error loading hardware configuration file 1");
	}
	if (!ControlHardwareInterfaceLoadedSuccessfully) {
		try {
			CLA.Cleanup();
			CLA.Create(/*InitializeAfx*/ false, /*InitializeAfxSocket*/ false);
		}
		catch (...) {
			ControlMessageBox("Error during cleanup");
		}
	}
	return ControlHardwareInterfaceLoadedSuccessfully;
}


int main() {
	cout << "Class wrapped API, using exceptions" << endl;
	//try {  //happens in class constructor
	//	CLA.Create(/*InitializeAfx*/ true, /*InitializeAfxSocket*/ true);
	//}
	//catch (...) {
	//	AddErrorMessage("Initialization failed");
	//	return 1; // Initialization failed
	//}
	if (!CLA.IsCreated()) {
		AddErrorMessage("Initialization failed");
		return 1; // Initialization failed
	}
	try {
		if (!LoadControlHardwareInterface()) {
			AddErrorMessage("Error loading hardware configuration file 2");

			CLA.AddDeviceSequencer(0, "OpticsFoundrySequencerV1", "192.168.1.90", 7, true, 0, 100, 10, false, true, true, true);
			CLA.AddDeviceAnalogOut16bit(0, 24, 4, true, -10, 10);
			CLA.AddDeviceAnalogOut16bit(0, 552, 4, true, -10, 10);
			CLA.AddDeviceDigitalOut(0, 1, 16);
			CLA.AddDeviceDigitalOut(0, 2, 16);
			CLA.AddDeviceAD9854(0, 232, 2, 300000000, 1, 1);
			CLA.AddDeviceAD9858(0, 652, 1200000000, 1);
			CLA.AddDeviceAD9959(0, 21, 1000000000, 1, 0);
			CLA.Initialize();
		}
	}
	catch (...) {
		ControlMessageBox("Error loading hardware configuration file 3");
		try {
			CLA.Cleanup();
		}
		catch (...) {
			ControlMessageBox("Error during cleanup");
		}
		//CLA.Cleanup();  //happens in class destructor
		return -1;
	}



	CLA.SwitchDebugMode(true, "DebugSequencer");
	try { CLA.IsReady(); }
	catch (...) {
		AddErrorMessage("Not all sequencers connected");
		CLA.Cleanup();
		return -1;
	}
	//test
	uint8_t* buffer = nullptr;
	for (int i = 0; i < 10; i++) {
		cout << "Iteration " << i << ": ";
		try {
			Time starttime = Clock::now();
			CLA.StartAssemblingSequence();

			//start data acquisition. This is an example for a command for which we didn't yet provide a convenience function in the DLL. 
			//In this somewhat convoluted manner one can achieve anything without API interface changes
			/*
			uint8_t ChannelNumber = 0;
			uint32.t NumberOfDataPoints = 1000;
			double DelayBetweenDataPoints.in.ms.in.ms = 0.02;
			CLA.SetValueSerialDevice(0, 0, 0, (uint8_t*)&ChannelNumber, 8);
			CLA.SetValueSerialDevice(0, 0, 1, (uint8_t*)&NumberOfDataPoints, 32);
			CLA.SetValueSerialDevice(0, 0, 2, (uint8_t*)&DelayBetweenDataPoints.in.ms.in.ms, 64);
			CLA.SetValueSerialDevice(0, 0, 3, (uint8_t*)&ChannelNumber, 8); //starts the acquisition
			*/

			//this is the same command using a convenience function
			CLA.SequencerStartAnalogInAcquisition(0, 0, 1000, 0.02);

			for (int j = 1; j < 100; j++) {
				CLA.SetVoltage(0, 24, 10.0 * j / 100.0);
				uint16_t data = 0xffff;
				CLA.SetValue(0, 1, 0, (uint8_t*)&data, 16);
				CLA.Wait_ms(0.1);
				data = 0;
				CLA.SetValue(0, 1, 0, (uint8_t*)&data, 16);
				CLA.Wait_ms(0.1);
				double Frequency = 1000.0 * j / 100.0;
				CLA.SetValue(0, 232, 0, (uint8_t*)&Frequency, 64);
			}
			CLA.Wait_ms(10);
			CLA.ExecuteSequence();
			bool running = false;
			unsigned long long DataPointsWritten = 0;
			CLA.GetSequenceExecutionStatus(running, DataPointsWritten);

			unsigned long buffer_length = 0;
			unsigned long EndTimeOfCycle = 0;
			CLA.WaitTillEndOfSequenceThenGetInputData(buffer, buffer_length, EndTimeOfCycle, 10);
			Duration duration = Clock::now() - starttime;
			cout << "Duration: " << milliSeconds(duration) << " ms  Buffer length : " << buffer_length << endl;
		}
		catch (const CLA_Exception& e) {
			ControlMessageBox(e.what());
		}
		catch (...) {
			AddErrorMessage("Error during sequence execution");
		}

	}
	try {
		CLA.Cleanup();
	}
	catch (...) {
		AddErrorMessage("Error during cleanup");
	}
	return 0;
}

#else


bool LoadControlHardwareInterface() {
	bool ControlHardwareInterfaceLoadedSuccessfully = false;
	try {
		bool success = true;
		try { CLA_LoadFromJSONFile(ConfigFileName); }
		catch (...) {
			success = false;
		}
		CLA_Initialize();
		bool ready = true;
		try { CLA_IsReady(); }
		catch (...) { ready = false; }
		if (ready) {
			if (!success) {
				ControlMessageBox("Warning: Loading of hardware configuration file worked only partially.");
			}
			ControlHardwareInterfaceLoadedSuccessfully = true;
			//AddErrorMessage("Hardware configuration file loaded");
		}
		else {
			if (success) {
				AddErrorMessage("Warning: Hardware configuration file did not contain a sequencer with ID=0.");
			}
		}
	}
	catch (const CLA_Exception& e) {
		ControlMessageBox(e.what());
	}
	catch (...) {
		ControlMessageBox("Error loading hardware configuration file 1");
	}
	if (!ControlHardwareInterfaceLoadedSuccessfully) {
		try {
			CLA_Cleanup();
			CLA_Create(/*InitializeAfx*/ false, /*InitializeAfxSocket*/ false);
		}
		catch (...) {
			ControlMessageBox("Error during cleanup");
		}
	}
	return ControlHardwareInterfaceLoadedSuccessfully;
}


int main() {
	cout << "Bare function API, using exceptions" << endl;
	try {
		CLA_Create(/*InitializeAfx*/ true, /*InitializeAfxSocket*/ true);
	}
	catch (...) {
		AddErrorMessage("Initialization failed");
		return 1; // Initialization failed
	}
	try {
		if (!LoadControlHardwareInterface()) {
			AddErrorMessage("Error loading hardware configuration file 2");

			CLA_AddDeviceSequencer(0, "OpticsFoundrySequencerV1", "192.168.1.90", 7, true, 0, 100, 10, false, true, true, true);
			CLA_AddDeviceAnalogOut16bit(0, 24, 4, true, -10, 10);
			CLA_AddDeviceAnalogOut16bit(0, 552, 4, true, -10, 10);
			CLA_AddDeviceDigitalOut(0, 1, 16);
			CLA_AddDeviceDigitalOut(0, 2, 16);
			CLA_AddDeviceAD9854(0, 232, 2, 300000000, 1, 1);
			CLA_AddDeviceAD9858(0, 652, 1200000000, 1);
			CLA.AddDeviceAD9959(0, 21, 1000000000, 1, 0);
			CLA_Initialize();
		}
	}
	catch (...) {
		ControlMessageBox("Error loading hardware configuration file 3");
		try {
			CLA_Cleanup();
		}
		catch (...) {
			ControlMessageBox("Error during cleanup");
		}
		CLA_Cleanup();
		return -1;
	}



	CLA_SwitchDebugMode(true, "DebugSequencer");
	try { CLA_IsReady(); }
	catch (...) {
		AddErrorMessage("Not all sequencers connected");
		CLA_Cleanup();
		return -1;
	}
	//test
	uint8_t* buffer = nullptr;
	for (int i = 0; i < 10; i++) {
		cout << "Iteration " << i << ": ";
		try {
			Time starttime = Clock::now();
			CLA_StartAssemblingSequence();

			//start data acquisition. This is an example for a command for which we didn't yet provide a convenience function in the DLL. 
			//In this somewhat convoluted manner one can achieve anything without API interface changes
			/*
			uint8_t ChannelNumber = 0;
			uint32_t NumberOfDataPoints = 1000;
			double DelayBetweenDataPoints_in_ms_in_ms = 0.02;
			CLA_SetValueSerialDevice(0, 0, 0, (uint8_t*)&ChannelNumber, 8);
			CLA_SetValueSerialDevice(0, 0, 1, (uint8_t*)&NumberOfDataPoints, 32);
			CLA_SetValueSerialDevice(0, 0, 2, (uint8_t*)&DelayBetweenDataPoints_in_ms_in_ms, 64);
			CLA_SetValueSerialDevice(0, 0, 3, (uint8_t*)&ChannelNumber, 8); //starts the acquisition
			*/
			
			//this is the same command using a convenience function
			CLA_SequencerStartAnalogInAcquisition(0, 0, 1000, 0.02);
			
			for (int j = 1; j < 100; j++) {
				CLA_SetVoltage(0, 24, 10.0 * j / 100.0);
				uint16_t data = 0xffff;
				CLA_SetValue(0, 1, 0, (uint8_t*)&data, 16);
				CLA_Wait_ms(0.1);
				data = 0;
				CLA_SetValue(0, 1, 0, (uint8_t*)&data, 16);
				CLA_Wait_ms(0.1);
				double Frequency = 1000.0 * j / 100.0;
				CLA_SetValue(0, 232, 0, (uint8_t*)&Frequency, 64);
			}
			CLA_Wait_ms(10);
			CLA_ExecuteSequence();
			bool running = false;
			unsigned long long DataPointsWritten = 0;
			CLA_GetSequenceExecutionStatus(running, DataPointsWritten);

			unsigned long buffer_length = 0;
			unsigned long EndTimeOfCycle = 0;
			CLA_WaitTillEndOfSequenceThenGetInputData(buffer, buffer_length, EndTimeOfCycle, 10);
			Duration duration = Clock::now() - starttime;
			cout << "Duration: " << milliSeconds(duration) << " ms  Buffer length : " << buffer_length << endl;
		}
		catch (const CLA_Exception& e) {
			ControlMessageBox(e.what());
		}
		catch (...) {
			AddErrorMessage("Error during sequence execution");
		}

	}
	try {
		CLA_Cleanup();
	}
	catch (...) {
		AddErrorMessage("Error during cleanup");
	}
	return 0;
}

#endif //API_CLASS

#else //THROW_EXCEPTIONS

#ifdef API_CLASS

ControlLight_API CLA;


bool LoadControlHardwareInterface() {
	bool ControlHardwareInterfaceLoadedSuccessfully = false;
	try {
		bool success = CLA.LoadFromJSONFile(ConfigFileName);
		CLA.Initialize();
		if (CLA.IsReady()) {
			if (!success) {
				ControlMessageBox("Warning: Loading of hardware configuration file worked only partially.");
			}
			ControlHardwareInterfaceLoadedSuccessfully = true;
			//AddErrorMessage("Hardware configuration file loaded");
		}
		else {
			if (success) {
				AddErrorMessage("Warning: Hardware configuration file did not contain a sequencer with ID=0.");
			}
		}
	}
	catch (...) {
		AddErrorMessage("Error loading hardware configuration file 1");
	}
	if (!ControlHardwareInterfaceLoadedSuccessfully) {
		CLA.Cleanup();
		CLA.Create(/*InitializeAfx*/ false, /*InitializeAfxSocket*/ false);
	}
	return ControlHardwareInterfaceLoadedSuccessfully;
}


int main() {
	cout << "Class wrapped API, using bool error return value" << endl;
	if (!CLA.IsCreated()) {
		ControlMessageBox("Error while initializing CLA class");
		return 1; // Initialization failed
	}
	if (!LoadControlHardwareInterface()) {
		AddErrorMessage("Error loading hardware configuration file 2");

		CLA.AddDeviceSequencer(0, "OpticsFoundrySequencerV1", "192.168.1.90", 7, true, 0, 100, 10, false, true, true, true);
		CLA.AddDeviceAnalogOut16bit(0, 24, 4, true, -10, 10);
		CLA.AddDeviceAnalogOut16bit(0, 552, 4, true, -10, 10);
		CLA.AddDeviceDigitalOut(0, 1, 16);
		CLA.AddDeviceDigitalOut(0, 2, 16);
		CLA.AddDeviceAD9854(0, 232, 2, 300000000, 1, 1);
		CLA.AddDeviceAD9858(0, 652, 1200000000, 1);
		CLA.AddDeviceAD9959(0, 21, 1000000000, 1, 0);
		CLA.Initialize();
	}



	CLA.SwitchDebugMode(true, "DebugSequencer");
	if (!CLA.IsReady()) {
		AddErrorMessage("Not all sequencers connected");
		CLA.Cleanup();
		return -1;
	}
	//test
	uint8_t* buffer = nullptr;
	for (int i = 0; i < 10; i++) {
		Time starttime = Clock::now();
		cout << "Iteration " << i << ": ";
		CLA.StartAssemblingSequence();

		//start data acquisition. This is an example for a command for which we didn't yet provide a convenience function in the DLL. 
		//In this somewhat convoluted manner one can achieve anything without API interface changes
		/*
		uint8_t ChannelNumber = 0;
		uint32_t NumberOfDataPoints = 1000;
		double DelayBetweenDataPoints_in_ms_in_ms = 0.02;
		CLA.SetValueSerialDevice(0, 0, 0, (uint8_t*)&ChannelNumber, 8);
		CLA.SetValueSerialDevice(0, 0, 1, (uint8_t*)&NumberOfDataPoints, 32);
		CLA.SetValueSerialDevice(0, 0, 2, (uint8_t*)&DelayBetweenDataPoints_in_ms_in_ms, 64);
		CLA.SetValueSerialDevice(0, 0, 3, (uint8_t*)&ChannelNumber, 8); //starts the acquisition
		*/

		//this is the same command using a convenience function
		CLA.SequencerStartAnalogInAcquisition(0, 0, 1000, 0.02);

		for (int j = 1; j < 100; j++) {
			CLA.SetVoltage(0, 24, 10.0 * j / 100.0);
			uint16_t data = 0xffff;
			CLA.SetValue(0, 1, 0, (uint8_t*)&data, 16);
			CLA.Wait_ms(0.1);
			data = 0;
			CLA.SetValue(0, 1, 0, (uint8_t*)&data, 16);
			CLA.Wait_ms(0.1);
			double Frequency = 1000.0 * j / 100.0;
			CLA.SetValue(0, 232, 0, (uint8_t*)&Frequency, 64);
		}
		CLA.Wait_ms(10);
		CLA.ExecuteSequence();
		bool running = false;
		unsigned long long DataPointsWritten = 0;
		CLA.GetSequenceExecutionStatus(running, DataPointsWritten);

		unsigned long buffer_length = 0;
		unsigned long EndTimeOfCycle = 0;
		CLA.WaitTillEndOfSequenceThenGetInputData(buffer, buffer_length, EndTimeOfCycle, 10);
		Duration duration = Clock::now() - starttime;
		cout << "Duration: " << milliSeconds(duration) << " ms  Buffer length : " << buffer_length << endl;

	}
	//CLA.Cleanup();//this happens in CLA desctuctor
	return 0;
}

#else //API_CLASS

bool LoadControlHardwareInterface() {
	bool ControlHardwareInterfaceLoadedSuccessfully = false;
	try {
		bool success = CLA_LoadFromJSONFile(ConfigFileName);
		CLA_Initialize();
		if (CLA_IsReady()) {
			if (!success) {
				ControlMessageBox("Warning: Loading of hardware configuration file worked only partially.");
			}
			ControlHardwareInterfaceLoadedSuccessfully = true;
			//AddErrorMessage("Hardware configuration file loaded");
		}
		else {
			if (success) {
				AddErrorMessage("Warning: Hardware configuration file did not contain a sequencer with ID=0.");
			}
		}
	}
	catch (...) {
		AddErrorMessage("Error loading hardware configuration file 1");
	}	
	if (!ControlHardwareInterfaceLoadedSuccessfully) {
		CLA_Cleanup();
		CLA_Create(/*InitializeAfx*/ false, /*InitializeAfxSocket*/ false);
	}
	return ControlHardwareInterfaceLoadedSuccessfully;
}

void RampVoltage(unsigned int Sequencer, unsigned int Address, double StartVoltage, double TargetVoltage, double Duration_in_ms, double StepSize_in_ms) {
	unsigned long NumberOfSteps = (unsigned long)(Duration_in_ms / StepSize_in_ms);
	double StepSize = (TargetVoltage - StartVoltage) / (double)NumberOfSteps;
	double Voltage = StartVoltage;
	for (unsigned long i = 0; i < NumberOfSteps; i++) {
		CLA_SetVoltage(Sequencer, Address, Voltage);
		CLA_Wait_ms(StepSize_in_ms);
		Voltage += StepSize;
	}
	CLA_SetVoltage(Sequencer, Address, TargetVoltage);
}

bool InitializeSystem() {
	cout << "Bare function API, using bool error return value" << endl;


	bool DemoSmartSequencer = false;

	if (!CLA_Create(/*InitializeAfx*/ true, /*InitializeAfxSocket*/ true)) {
		return false; // Initialization failed
	}
	if (!LoadControlHardwareInterface()) {
		AddErrorMessage("Error loading hardware configuration file 2");

		CLA_AddDeviceSequencer(0, "OpticsFoundrySequencerV1", "192.168.1.90", 7, true, 0, 100, 10, false, true, true, true);
		CLA_AddDeviceAnalogOut16bit(0, 24, 4, true, -10, 10);
		CLA_AddDeviceAnalogOut16bit(0, 552, 4, true, -10, 10);
		CLA_AddDeviceDigitalOut(0, 1, 16);
		CLA_AddDeviceDigitalOut(0, 2, 16);
		CLA_AddDeviceAD9854(0, 232, 2, 300000000, 1, 1);
		CLA_AddDeviceAD9858(0, 652, 1200000000, 1);
		CLA_AddDeviceAD9959(0, 21, 1000000000, 1, false, 0);
		CLA_Initialize();
	}


	//CLA_UseEdgeTriggeredLatches(0, true);  //ToDo: check that edge triggered latches work
	//CLA_SwitchDebugMode(true, "DebugSequencer");  //If on, FPGA sends debug info over USB COM port, which slows it down
	if (!CLA_IsReady()) {
		AddErrorMessage("Not all sequencers connected");
		CLA_Cleanup();
		return false;
	}
	return true;
}

typedef enum
{
	E_TestAnalogInput, 
	E_TestDigitalInput, 
	E_TestTimeTagger,
	E_TestNothing
} E_TestInputType;

constexpr E_TestInputType InputTestType = E_TestAnalogInput;

void DemoSequence(unsigned long CycleNumber) {

	//instert the addresses of your IO cards here
	constexpr uint8_t SequencerNr = 0;
	constexpr uint8_t DigOut_0_addr = 3;
	constexpr uint8_t DigOut_1_addr = 2;
	constexpr uint8_t AD9959_0_addr = 1;
	constexpr uint8_t AD9959_1_addr = 4;
	constexpr uint8_t AD9959_2_addr = 3;
	constexpr uint8_t AD9854_0_addr = 136;
	constexpr uint8_t AnaOut_0_addr = 8;
	constexpr uint8_t SerialPort_0_SlotNr = 9;
	constexpr uint8_t SerialPort_1_SlotNr = 6;


	//select which card you want to test
	constexpr uint8_t DigOutAddr = DigOut_0_addr;
	constexpr uint8_t AnaOutAddr = AnaOut_0_addr;
	constexpr uint8_t AD9959Addr = AD9959_0_addr;
	constexpr uint8_t AD9854Addr = AD9854_0_addr;
	constexpr uint8_t SerialPortSlotNr = SerialPort_0_SlotNr;

	CLA_StartAssemblingSequence();  //starts sequence and stores timetag. If DemoSequence is called from DemoSequencerCyclicSequencing, the sequence waits after that timetag till the clock cycle counter in the FPGA reaches the target
	CLA_SwitchSequencerBuzzer(/*SequencerNr*/ 0, true);
	CLA_SequencerWriteSystemTimeToInputMemory(SequencerNr); //a second time tag. When cycling sequences, this allows to determine the time the FPGA waited for a trigger. This time should always be reasonably large (a few 10ms at least) to accomodate timing fluctuations of the PC and the ethernet connection.
	CLA_SequencerWriteInputMemory(SequencerNr, CycleNumber); //write current cycle number to the input memory. This is used to verify if data of the correct cycle was retrieved.
	CLA_SequencerWriteInputMemory(SequencerNr, 6);  //a narker, just to see we can write to the input memory. Can e.g. be used to clearly, human readably, mark different sections of the input memory data stream. This is mostly good for debugging.
	CLA_SequencerWriteInputMemory(SequencerNr, 7);  //a narker, just to see we can write to the input memory

	CLA_SequencerSwitchDebugLED(SequencerNr, 1);
	CLA_SequencerAddMarker(SequencerNr, 1);//for debug: displays marker (here "1") on ZYNQ USB port output (use Termite or similar to see it)
	//CLA_SetDigitalOutput(SequencerNr, /*Addr*/ DigOutAddr, /* BitNr */ 0, true);
	CLA_Wait_ms(1);
	
	//Thesse loops allow you to quickly check if a digital output board works. Output number N should blink N+1 times. Outputs of unaddressed cards should not change. 
	for (int BitNr = 0; BitNr < 16; BitNr++) {
		for (int n = 0; n < BitNr + 1; n++) {
			CLA_SetDigitalOutput(SequencerNr, /*Addr*/ DigOutAddr, BitNr, true);
			//CLA_SetSequencerDigitalOut(SequencerNr, 0);
			//CLA_SwitchSequencerBuzzer(SequencerNr, false);
			CLA_SequencerSwitchDebugLED(SequencerNr, 0);
			CLA_Wait_ms(0.1);
			CLA_SetDigitalOutput(SequencerNr, /*Addr*/ DigOutAddr, BitNr, false);
			//CLA_SetSequencerDigitalOut(SequencerNr, 128);
			//CLA_SwitchSequencerBuzzer(SequencerNr, true);
			CLA_SequencerSwitchDebugLED(SequencerNr, 1);
			CLA_Wait_ms(0.1);
		}
	}
	CLA_SetSequencerDigitalOut(SequencerNr, 0);

	//Test AD9854 boards
	CLA_SetFrequency(0, AD9854Addr, 10);
	CLA_SetPower(0, AD9854Addr, 100);
	 
	//Test input board:
	//for (uint8_t n = 0; n<12; n++) {
	//	CLA_SelectRackSlot(SequencerNr, /*RackNr*/ 0, n);
	//	CLA_Wait_ms(100);
	//}
	
	//At each moment only one rack slot is allowed to act as input and send data to the FPGA.
	//This is achieved by a rack slot arbiter on the backplane.
	//This tests the reliability of the arbiter by blinking the rack slot selection LED, available on e.g. the serial IO board. 
	for (int j = 0; j < 12; j++) {
		CLA_SelectRackSlot(SequencerNr, /*RackNr*/ 0, j);
		CLA_Wait_ms(50);
		//uint8_t r = 16*rand()/RAND_MAX;
		//if (r == SerialPortSlotNr) r = SerialPortSlotNr+1;
		//if (r > 15) r = 0;
		//CLA_SelectRackSlot(SequencerNr, /*RackNr*/ 0, r);
		//CLA_Wait_ms(50);
	}
	
	CLA_SelectRackSlot(SequencerNr, /*RackNr*/ 0, SerialPortSlotNr);

	if (InputTestType == E_TestAnalogInput) {
		//Test analog in with convenience function
		//@param analog_in_type Analog in board type. 0: AQuRA MCP3208 analog in board; 1: MCP3208 12-bit ADC on SerialPortBoard; 2: ADS1256  24-bit ADC 
		CLA_SequencerStartAnalogInAcquisition(SequencerNr, /*AnalogInType*/ 2, /*SPI_CS*/ 0, /*AnalogInChannelNr*/ 0, /*NumberOfDataPoints*/ 500, /*SamplingPeriod_in_ms*/ 0.1);
		CLA_Wait_ms(100);
	}


	//Test analogIn, pedestrian way
	//start data acquisition. This is an example for a command for which we didn't yet provide a convenience function in the DLL. 
	//In this somewhat convoluted manner one can achieve anything without API interface changes
	/*
	uint8_t ChannelNumber = 0;
	uint32_t NumberOfDataPoints = 1000;
	double DelayBetweenDataPoints_in_ms_in_ms = 0.02;
	CLA_SetValueSerialDevice(0, 0, 0, (uint8_t*)&AnalogInType, 8);
	CLA_SetValueSerialDevice(0, 0, 1, (uint8_t*)&SPI_CS, 8);
	CLA_SetValueSerialDevice(0, 0, 2, (uint8_t*)&ChannelNumber, 8);
	CLA_SetValueSerialDevice(0, 0, 3, (uint8_t*)&NumberOfDataPoints, 32);
	CLA_SetValueSerialDevice(0, 0, 4, (uint8_t*)&DelayBetweenDataPoints_in_ms_in_ms, 64);
	CLA_SetValueSerialDevice(0, 0, 5, (uint8_t*)&ChannelNumber, 8); //starts the acquisition
	*/

	if (InputTestType == E_TestDigitalInput) {
		//Test repeated digital in. Connect a time varying digital signal to the digital input board, available e.g. on the serial IO board.
		//The digital port is sampled regularly and the result + time stamp stored in the input memory
		//input_buf_mem_data[7:0] <= core_dig_in_sync;
		//input_buf_mem_data[28:8] <= INPUT_REPEAT_nr;
		//input_buf_mem_data[31:29] <= 3'b010;  (magic number to be more sure that this input memory entry came from digital input)
		/// @param RepeatedOutInCommand the command to execute for each data point. 0: stop; 1: repeated SPI transfer; 2: repeated digital in; 3: digital in event tagger 
		CLA_SequencerRepeatedOutIn(SequencerNr, /*NumberOfDataPoints*/ 200, /*SamplingPeriod_in_ms*/ 1, /* RepeatedOutInCommand*/ 2);
		CLA_Wait_ms(100);
	}

	if (InputTestType == E_TestTimeTagger) {
		//Test event time tagger. Connect a time varying digital signal to the digital input board, avaiable e.g. on the serial IO board.
		/// @param RepeatedOutInCommand the command to execute for each data point. 0: stop; 1: repeated SPI transfer; 2: repeated digital in; 3: digital in event tagger 
		/// for 3: if dig in changes, safes dig in on input memory bit 0:7, bit 8: counter overflow, bit 9: 4-entry fifo overflow, bit 10:31: clock cycle counter; runs till stopped by setting RepeatedOutInCommand to 0 with new SequencerRepeatedOutIn command.
		//Output data format (32-bit words):
		//bit 0 to 7: 8-bit input port patterm
		//bit 8: 1 means timer overflow; this enables one to calculate the timestamp beyond the 22 bit length of the timer counter
		//bit 9: 1 means 8-entry fifo overflow, i.e. events have been lost because BRAM wasn't fast enough to store them
		//bit 10 to 31: timer, counting 1 up every 10ns, overflowing every 2^22 * 10ns = 41.94304 ms
		CLA_SequencerRepeatedOutIn(SequencerNr, /*NumberOfDataPoints*/ 1000, /*SamplingPeriod_in_ms*/ 1, /* RepeatedOutInCommand*/ 3);
		CLA_Wait_ms(10);
		CLA_SequencerRepeatedOutIn(SequencerNr, /*NumberOfDataPoints*/ 1, /*SamplingPeriod_in_ms*/ 1, /* RepeatedOutInCommand*/ 0);
	}

	//Test AD9959 DDS
	CLA_Reset(SequencerNr, AD9959Addr);
	//Usually, an IOUpdate pulse is sent out automatically after each SPI command
	//However, to program phases, we first need to send out all commands programming all channels and then finish with one IO update pulse that updates everything
	CLA_SetIOUpdateEnabled(SequencerNr, AD9959Addr, false);
	CLA_SetFrequencyOfChannel(SequencerNr, AD9959Addr, 0, 0.1);//in MHz
	CLA_SetPowerOfChannel(SequencerNr, AD9959Addr, 0, 100); // in %
	CLA_SetPhaseOfChannel(SequencerNr, AD9959Addr, 0, 0);

	CLA_SetFrequencyOfChannel(SequencerNr, AD9959Addr, 1, 0.1);//in MHz
	CLA_SetPowerOfChannel(SequencerNr, AD9959Addr, 1, 100); // in %
	CLA_SetPhaseOfChannel(SequencerNr, AD9959Addr, 1, 90);
	
	CLA_SetFrequencyOfChannel(SequencerNr, AD9959Addr, 2, 0.1);//in MHz
	CLA_SetPowerOfChannel(SequencerNr, AD9959Addr, 2, 100); // in %
	CLA_SetPhaseOfChannel(SequencerNr, AD9959Addr, 2, 180);
	
	CLA_SetFrequencyOfChannel(SequencerNr, AD9959Addr, 3, 0.1);//in MHz
	CLA_SetPowerOfChannel(SequencerNr, AD9959Addr, 3, 100); // in %
	//We reanable automatic IO Update. The next SPI command will be written and then an IO Update will be sent that activates all newly programmed parameter values
	CLA_SetIOUpdateEnabled(SequencerNr, AD9959Addr, true);
	CLA_SetPhaseOfChannel(SequencerNr, AD9959Addr, 3, 270);
	
	/*CLA_Wait_ms(500);
	for (int j = 1; j < 100; j++) {
		CLA_Wait_ms(0.002);
		CLA_SetFrequencyOfChannel(SequencerNr, AD9959Addr, 1, 10.0 * j / 100.0);//in MHz
	}*/
	
	for (int j = 1; j < 100; j=j+10) {
		CLA_SetVoltage(SequencerNr, AnaOutAddr, 10.0 * j / 100.0);
		uint16_t data = 0xffff;
		CLA_SetValue(SequencerNr, DigOutAddr, 0, (uint8_t*)&data, 16);
		CLA_Wait_ms(0.002);
		data = 0;
		CLA_SetValue(SequencerNr, DigOutAddr, 0, (uint8_t*)&data, 16);
		CLA_Wait_ms(0.002);
		//double Frequency = 1000.0 * j / 100.0;
		CLA_SetFrequencyOfChannel(SequencerNr, AD9959Addr, 1, 10.0 * j/100.0);//in MHz
		//CLA_SetValue(SequencerNr, AD9959Addr, 0, (uint8_t*)&Frequency, 64);
		//CLA_Wait_ms(10);
	}
	CLA_SetFrequencyOfChannel(SequencerNr, AD9959Addr, 1, 0.1);//in MHz
	CLA_Wait_ms(0.10);
	//A very simple ramp procedure. ToDo: program ramp management system
	RampVoltage(SequencerNr, /*Address*/ AnaOutAddr, /*StartVoltage*/ -10, /* TargetVoltage*/ 10, /*Duration_in_ms*/ 100, /*StepSize_in_ms*/ 0.1);
	CLA_SequencerSwitchDebugLED(SequencerNr, 0);
	CLA_SwitchSequencerBuzzer(/*SequencerNr*/ 0, false);
	CLA_SetDigitalOutput(SequencerNr, /*Addr*/ DigOutAddr, /* BitNr */ 0, false);
	CLA_Wait_ms(10);
	CLA_SequencerWriteSystemTimeToInputMemory(SequencerNr); //store FPGA counter as a timestamp so that one can easily determine the exact sequence duration
	//CLA_SelectRackSlot(SequencerNr, /*RackNr*/ 0, 0);
}


void DemoSequenceShort(unsigned long CycleNumber) {
	//A short test sequence for debugging
	constexpr uint8_t SequencerNr = 0;
	constexpr uint8_t DigOut_0_addr = 3;
	constexpr uint8_t DigOut_1_addr = 2;
	constexpr uint8_t AD9959_0_addr = 1;
	constexpr uint8_t AD9959_1_addr = 4;
	constexpr uint8_t AnaOut_0_addr = 8;

	constexpr uint8_t DigOutAddr = DigOut_0_addr;
	constexpr uint8_t AnaOutAddr = AnaOut_0_addr;
	constexpr uint8_t AD9959Addr = AD9959_0_addr;


	CLA_StartAssemblingSequence();
	CLA_SequencerWriteSystemTimeToInputMemory(SequencerNr);
	CLA_SequencerWriteInputMemory(SequencerNr, CycleNumber);
	CLA_SequencerWriteInputMemory(SequencerNr, 6);  //a narker, just to see we can write to the input memory
	CLA_SequencerWriteInputMemory(SequencerNr, 7);  //a narker, just to see we can write to the input memory
	CLA_SwitchSequencerBuzzer(/*SequencerNr*/ 0, true);


	
	//Test AD9959 DDS
	CLA_Reset(SequencerNr, AD9959Addr);

	
	//Usually, an IOUpdate pulse is sent out automatically after each SPI command
	//However, to program phases, we first need to send out all commands programming all channels and then finish with one IO update pulse that updates everything
	CLA_SequencerWriteInputMemory(SequencerNr, 5);  //a narker, just to see we can write to the input memory
	CLA_SetIOUpdateEnabled(SequencerNr, AD9959Addr, false);
	CLA_SequencerWriteInputMemory(SequencerNr, 6);  //a narker, just to see we can write to the input memory
	CLA_SetFrequencyOfChannel(SequencerNr, AD9959Addr, 0, 0.1);//in MHz
	CLA_SequencerWriteInputMemory(SequencerNr, 7);  //a narker, just to see we can write to the input memory
	CLA_SetPowerOfChannel(SequencerNr, AD9959Addr, 0, 100); // in %
	CLA_SequencerWriteInputMemory(SequencerNr, 8);  //a narker, just to see we can write to the input memory
	CLA_SetPhaseOfChannel(SequencerNr, AD9959Addr, 0, 0);
	CLA_SequencerWriteInputMemory(SequencerNr, 9);  //a narker, just to see we can write to the input memory

	CLA_SetFrequencyOfChannel(SequencerNr, AD9959Addr, 1, 0.1);//in MHz
	CLA_SetPowerOfChannel(SequencerNr, AD9959Addr, 1, 100); // in %
	CLA_SetPhaseOfChannel(SequencerNr, AD9959Addr, 1, 90);

	CLA_SetFrequencyOfChannel(SequencerNr, AD9959Addr, 2, 0.1);//in MHz
	CLA_SetPowerOfChannel(SequencerNr, AD9959Addr, 2, 100); // in %
	CLA_SetPhaseOfChannel(SequencerNr, AD9959Addr, 2, 180);

	CLA_SetFrequencyOfChannel(SequencerNr, AD9959Addr, 3, 0.1);//in MHz
	CLA_SetPowerOfChannel(SequencerNr, AD9959Addr, 3, 100); // in %
	//We reanable automatic IO Update. The next SPI command will be written and then an IO Update will be sent that activates all newly programmed parameter values
	CLA_SetIOUpdateEnabled(SequencerNr, AD9959Addr, true);
	CLA_SetPhaseOfChannel(SequencerNr, AD9959Addr, 3, 270);

	
	CLA_Wait_ms(10);
	CLA_SwitchSequencerBuzzer(/*SequencerNr*/ 0, false);
	CLA_SequencerWriteSystemTimeToInputMemory(SequencerNr);
	//CLA_SelectRackSlot(SequencerNr, /*RackNr*/ 0, 0);
}

void SaveInputDataToFile(const std::string& filename,
                         const uint32_t* buffer,
                         unsigned long buffer_length)
{
    FILE* file = std::fopen(filename.c_str(), "w");
    if (!file) {
		cerr << "Couldn't open file for writing"  <<  endl;
        return;
    }

    for (unsigned long i = 0; i < buffer_length; ++i) {

		if (InputTestType == E_TestDigitalInput) {
			//To test repeated digital input reading
			uint8_t low_byte = buffer[i];
			std::string bin = std::bitset<8>(low_byte).to_string();
			std::fprintf(file, "%lu %u %s\n", i, buffer[i], bin.c_str());
		}

		if (InputTestType == E_TestTimeTagger) {
			//To test digital input as event time tagger
			uint8_t low_byte = buffer[i];
			uint8_t second_byte = buffer[i] >> 8;
			std::string bin = std::bitset<8>(low_byte).to_string();
			std::string bin2 = std::bitset<8>(second_byte).to_string();
			std::fprintf(file, "%lu %lu %s %s\n", i, buffer[i] >> 10, bin2.c_str(), bin.c_str());
		}

		if (InputTestType == E_TestAnalogInput) {
			//To test analog input
			uint8_t help = buffer[i] & 0xff;
			std::string bin0 = std::bitset<8>(help).to_string();
			help = (buffer[i] >> 8) & 0xff;
			std::string bin1 = std::bitset<8>(help).to_string();
			help = (buffer[i] >> 16) & 0xff;

			std::string bin2 = std::bitset<8>(help).to_string();
			help = (buffer[i] >> 24) & 0xff;

			std::string bin3 = std::bitset<8>(help).to_string();

			std::fprintf(file, "%s %s %s %s %lu %lu %lu %li \n", bin3.c_str(), bin2.c_str(), bin1.c_str(), bin0.c_str(), i, buffer[i] >> 24, buffer[i] & 0xFFF, (int32_t)(buffer[i] << 8));
		}
    }

    std::fclose(file);
}


void DemoSequenceAnalyseData(unsigned long CycleNumber, uint32_t* buffer, const unsigned long& buffer_length, const unsigned long& EndTimeOfCycle, double PeriodicTriggerPeriod_in_ms) {
	static unsigned long long PreviousFPGASystemTime = 0;
	static unsigned int NumberOfTimesFailedRun = 0;
	static Time starttime = Clock::now();
	static Time last_starttime = Clock::now();
	if ((!buffer) || (buffer_length==0)) return;

	bool CycleSuccessful = true;
	//FPGA soft trigger SystemTime is in first 8 bytes thanks to CLA automatically putting WriteSystemTimeToInputMemory before cyclic trigger
	//Bytes 8 to 15 contain the FPGA SystemTime directly after the cyclic trigger, thanks to the
	//CA.Command("WriteSystemTimeToInputMemory();"); command in the sequence.
	//We use it to check if the time between two triggers is correct, i.e. if the total cycle duration is correct.
	unsigned long long FPGASystemTimeStart = ((unsigned long long*)buffer)[0]; // in units of the clock period, i.e. usually 10ns
	unsigned long FPGASystemTimeLow = buffer[2];
	unsigned long FPGASystemTimeHigh = buffer[3];
	unsigned long long FPGASystemTime = ((unsigned long long*)buffer)[1]; // in units of the clock period, i.e. usually 10ns
	//unsigned long long FPGASystemTimeAtSequenceEnd = ((unsigned long long*)Buffer)[BufferLength/2-2]; // in units of the clock period, i.e. usually 10ns
	unsigned long CycleNrFromBuffer = buffer[4];
	double WaitForTriggerTime = 0.00001 * (FPGASystemTime - FPGASystemTimeStart);
	//We check if the MOT loading time was ok. 
	//For that, PeriodicTriggerPeriod_in_ms must contain the duration of the previous sequence plus the desired MOT loading time.
	//The only variable part of the sequence is the blue MOT duration. 
	//We measure this blue MOT's duration by determining the time between the start of the last sequence and the start of this sequence.
	//The blue MOT duration is ElapsedFPGASystemTime - the duration of the last sequence.
	//We don't calculate the blue MOT duration explicitly, but check if ElapsedFPGASystemTime is within the expected range.
	unsigned long long ElapsedFPGASystemTime = FPGASystemTime - PreviousFPGASystemTime;
	unsigned long long SoftToHardTriggerDelay = FPGASystemTime - FPGASystemTimeStart;
	double CyclePeriodError = ElapsedFPGASystemTime - (PeriodicTriggerPeriod_in_ms * 100000);
	std::string ErrorMessages = "";
	if (ElapsedFPGASystemTime > PeriodicTriggerPeriod_in_ms * 100000 + 10) {
		ErrorMessages += " Overtime by " + std::format("{}", CyclePeriodError/100000) + " ms.";
		CycleSuccessful = false;
	}
	else if (ElapsedFPGASystemTime < PeriodicTriggerPeriod_in_ms * 100000 - 10) {
		ErrorMessages += " Undertime by " + std::format("{}", CyclePeriodError / 100000) + " ms.";
		CycleSuccessful = false;
	}
	if (CycleNumber != CycleNrFromBuffer) {
		ErrorMessages += " Cycle number slip (expected " + std::format("{}", CycleNumber) + ", got " + std::format("{}", CycleNrFromBuffer) + ").";
		CycleSuccessful = false;
	}
	PreviousFPGASystemTime = FPGASystemTime;
	
	last_starttime = starttime;
	starttime = Clock::now();
	Duration duration = last_starttime - starttime;
	std::string out_buf = std::format("{:4} {:4} {:4} {:4.0f} {:4.0f} {:4.0f} {:10} {:03X} {:08X} f{:03} rc{} {}",
		CycleNrFromBuffer,
		buffer_length,
		SoftToHardTriggerDelay,
		CyclePeriodError,
		milliSeconds(duration),
		WaitForTriggerTime,
		ElapsedFPGASystemTime,
		FPGASystemTimeHigh,
		FPGASystemTimeLow,
		NumberOfTimesFailedRun,
		(CycleSuccessful) ? 1 : 0,
		EndTimeOfCycle);
	std::string status = out_buf + ErrorMessages;
	cout << status << endl;

	if (buffer != NULL) {
		//process input data
		std::string filename = std::format("C:\\data\\input{:04}.dat", CycleNumber);
		SaveInputDataToFile(filename, buffer, buffer_length);
		//freeing buffer is done in CAL and shouldn't be done here.
	}
	else {
		cerr << "no input data received" << endl;
		CycleSuccessful = false;
	}
	if (!CycleSuccessful) NumberOfTimesFailedRun++;
}


void DemoSequencerSingleRun() {
	if (!InitializeSystem()) {
		return;
	}
	uint8_t* buffer = nullptr;
	constexpr unsigned long NrCycles = 10;
	for (unsigned long CycleNr = 0; CycleNr < NrCycles; CycleNr++) {
		Time starttime = Clock::now();
		cout << "Iteration " << CycleNr << ": ";
		//DemoSequence(CycleNr);
		DemoSequenceShort(CycleNr);
		CLA_ExecuteSequence();
		bool running = false;
		unsigned long long DataPointsWritten = 0;
		CLA_GetSequenceExecutionStatus(running, DataPointsWritten);

		unsigned long buffer_length = 0;
		unsigned long EndTimeOfCycle = 0;
		CLA_WaitTillEndOfSequenceThenGetInputData(buffer, buffer_length, EndTimeOfCycle, 10);
		DemoSequenceAnalyseData(CycleNr, (uint32_t*)buffer, buffer_length/4, EndTimeOfCycle, 0);

		//Duration duration = Clock::now() - starttime;
		//cout << "Duration: " << milliSeconds(duration) << " ms  Buffer length : " << buffer_length << endl;
	}
	CLA_Cleanup();
}


void DemoSequencerCyclicSequencing() {
	if (!InitializeSystem()) {
		return;
	}
	uint8_t* buffer = nullptr;
	//assemble sequence
	DemoSequence(0);
	double SequenceDuration_in_ms;
	CLA_GetTime_ms(SequenceDuration_in_ms);
	double WaitTimeAfterSequence_in_ms = 300;
	double PeriodicTriggerPeriod_in_ms = (SequenceDuration_in_ms + WaitTimeAfterSequence_in_ms);
	double PeriodicTriggerAllowedWaitTime_in_ms = PeriodicTriggerPeriod_in_ms + 2000;
	cout << "Cycling with " << PeriodicTriggerPeriod_in_ms << " ms period of which " << SequenceDuration_in_ms << " ms sequence duration." << endl;


	//Tell sequencer that we'll use cyclic sequencing. This updates trigger settings.
	CLA_SetPeriodicTrigger_ms(PeriodicTriggerPeriod_in_ms, PeriodicTriggerAllowedWaitTime_in_ms);
	
	//to speed up TCP/IP transmission of data from PC to sequencer, transmit only changes of sequence, if possible.
	CLA_TransmitOnlyDifferenceBetweenCommandSequenceIfPossible(true);

	cout << "Press any key to stop cyclic sequencing." << endl;
	unsigned long CycleNr = 0;
	while (!ConsoleKeyPressed()) {
		Time starttime = Clock::now();
		cout << "Iteration " << CycleNr << ": ";
		//We create sequence from scratch to update trigger settings and cycle number dependent sequence entries.
		DemoSequence(CycleNr);
		//CLA_ExecuteSequence("c:\\data\\DebugDemoSequencerCyclicSequence.txt"); //Use this version to create debug file
		CLA_ExecuteSequence(); //use this version to run without creating debug file
		bool running = false;
		unsigned long long DataPointsWritten = 0;
		CLA_GetSequenceExecutionStatus(running, DataPointsWritten);

		unsigned long buffer_length = 0;
		unsigned long EndTimeOfCycle = 0;
		CLA_WaitTillEndOfSequenceThenGetInputData(buffer, buffer_length, EndTimeOfCycle, 10);
		DemoSequenceAnalyseData(CycleNr, (uint32_t*)buffer, buffer_length/4, EndTimeOfCycle, PeriodicTriggerPeriod_in_ms);

		//wait a random timespan to test resynchronization
		double r = (1.0*rand()) / RAND_MAX;
		//cout << "Waiting " << 1000 * r << " ms to simulate large fluctuation in software command to start next sequence;";
		this_thread::sleep_for(r*100ms);
		//cout << " done" <<endl;

		//Duration duration = Clock::now() - starttime;
		//cout << "Duration: " << milliSeconds(duration) << " ms  Buffer length : " << buffer_length << endl;
		CycleNr++;
	}
	//Switch periodic trigger off by setting its period to 0ms.
	CLA_SetPeriodicTrigger_ms(0, 0);
	CLA_Cleanup();
}


void DemoPSI2CCommunication() {
	//Even without running a sequence, it is possible to communicate over I2C, using the programming systems (PS) I2C controller, i.e. the CPU is communicating, not the FPGA fabric as done with sequences
	if (!InitializeSystem()) {
		return;
	}
	//Select the slot of your serial port board.
	CLA_StartAssemblingSequence();  //starts sequence and stores timetag.
	CLA_SelectRackSlot(/*SequencerNr*/ 0, /*RackNr*/ 0, /*RackSlotNr*/ 9);
	CLA_ExecuteSequence();
	CLA_WaitTillEndOfSequence(1);

	//now write a few times to the I2C port
	for (unsigned long CycleNr = 0; CycleNr < 10; CycleNr++) {		
		//Test SerialPortBoardI2Cboard with signals from PS; 
		uint8_t address = 0xAB;
		bool I2C_success = false;
		CLA_TransmitI2CPort(/*I2C_port*/ 1, /*I2C_destination*/ 0, 0xFE, /*send_length*/ 1, &address, /*receive_length*/ 0, nullptr, /*I2CClockFrequencyInHz*/100000, I2C_success, /*fail_silently*/ false);
		cout << "Transmission to I2C port " << ((I2C_success) ? "successful" : "not successful") << endl;
	}
	CLA_Cleanup();
}


void DemoSequencerSoundBuzzer() {
	if (!InitializeSystem()) {
		return;
	}
	CLA_SwitchDebugMode(true, "DebugSequencer");  //If on, FPGA sends debug info over USB COM port, which slows it down
	CLA_StartAssemblingSequence();
	//Test AD9959 DDS
	//Sequencer firmware before 2026-11-26 needed some short commands here (e.g. CLA_Reset(0, 1)) whenever the sequence started with a long wait:
	//the level-sensitive DMA request interrupt re-triggered and the sequence was aborted. Fixed by making that interrupt edge sensitive.
	for (int n = 0; n < 2; n++) {
		CLA_SwitchSequencerBuzzer(/*SequencerNr*/ 0, true);
		CLA_Wait_ms(50);
		CLA_SwitchSequencerBuzzer(/*SequencerNr*/ 0, false);
		CLA_Wait_ms(50);
	}
	CLA_SequencerWriteSystemTimeToInputMemory(/*SequencerNr*/ 0); //store FPGA counter as a timestamp so that one can easily determine the exact sequence duration
	CLA_ExecuteSequence("c:\\data\\DebugDemoSequencerSoundBuzzerSequenceWorking.txt"); //Use this version to create debug file
	//CLA_ExecuteSequence(); //use this version to run without creating debug file
	//CLA_WaitTillEndOfSequence(10);
	uint8_t* buffer_8bit = nullptr;
	unsigned long buffer_length = 0;
	unsigned long EndTimeOfCycle = 0;
	CLA_WaitTillEndOfSequenceThenGetInputData( buffer_8bit, buffer_length, EndTimeOfCycle, 10);
	buffer_length /= 4;
	cout << "Return buffer length " << buffer_length << " 32-bit words" << endl;
	if (buffer_length < 4) {
		if (buffer_length == 0) cout << "Error: sequence returned nothing" << endl;
		return;
	}
	uint32_t* buffer = (uint32_t*)buffer_8bit;	
	unsigned long long FPGASystemTimeStart = ((unsigned long long*)buffer)[0]; // in units of the clock period, i.e. usually 10ns
	unsigned long long FPGASystemTimeAtSequenceEnd = ((unsigned long long*)buffer)[buffer_length/2 - 1]; // in units of the clock period, i.e. usually 10ns
	unsigned long long SequenceDuration_in_clock_cycles = FPGASystemTimeAtSequenceEnd - FPGASystemTimeStart;
	double SequenceDuration_in_ms = 0.001*0.001*10.0* SequenceDuration_in_clock_cycles;
	cout << "Sequence duration " << SequenceDuration_in_ms << "ms = " << SequenceDuration_in_clock_cycles << " clock cycles" << endl;
}


void DemoInterruptWaitTillEndOfSequence() {
	//Shows how another thread (e.g. the "Stop" button of a user interface) interrupts CLA_WaitTillEndOfSequence.
	//Needs sequencer firmware from 2026-11-27 on.
	if (!InitializeSystem()) {
		return;
	}
	for (bool StopSequence : {true, false}) {
		//a 10 s long sequence: beep, 10 s pause, beep
		CLA_StartAssemblingSequence();
		CLA_SwitchSequencerBuzzer(/*SequencerNr*/ 0, true);
		CLA_Wait_ms(50);
		CLA_SwitchSequencerBuzzer(/*SequencerNr*/ 0, false);
		for (int n = 0; n < 100; n++) CLA_Wait_ms(100);
		CLA_SwitchSequencerBuzzer(/*SequencerNr*/ 0, true);
		CLA_Wait_ms(50);
		CLA_SwitchSequencerBuzzer(/*SequencerNr*/ 0, false);
		CLA_ExecuteSequence();
		auto start = std::chrono::steady_clock::now();
		auto elapsed_s = [&start]() { return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count(); };
		std::thread interrupter([StopSequence]() {
			std::this_thread::sleep_for(std::chrono::seconds(1));
			CLA_InterruptWaitTillEndOfSequence(StopSequence);
		});
		bool finished = CLA_WaitTillEndOfSequence(/*timeout_in_s*/ 20);
		interrupter.join();
		cout << "Interrupt with StopSequence = " << StopSequence << ": wait returned after " << elapsed_s() << " s, "
			<< (finished ? "sequence finished" : CLA_GetLastError()) << endl;
		bool running = false;
		unsigned long long DataPointsWritten = 0;
		CLA_GetSequenceExecutionStatus(running, DataPointsWritten);
		cout << "  sequence " << (running ? "still running" : "not running") << endl;
		if (running) {
			finished = CLA_WaitTillEndOfSequence(/*timeout_in_s*/ 20);
			cout << "  second wait: " << (finished ? "sequence finished" : CLA_GetLastError()) << " after " << elapsed_s() << " s" << endl;
		}
	}
}

void DemoSmartSequencer() {
	//Demonstration of the command interpreter available on the ZYNQ Sequencer.
	//We implement a simple and slow VCO.

	cout << "Bare function API, using bool error return value" << endl;


	bool DemoSmartSequencer = false;

	if (!CLA_Create(/*InitializeAfx*/ true, /*InitializeAfxSocket*/ true)) {
		return; // Initialization failed
	}

	//the CPU sequence code needs the addresses on which devices are installed. Declare those here.
	unsigned int AD98450Address = 16;
	unsigned int AnalogInChannel = 0;
	unsigned int AnalogOutBoardStartAddress = 20;
	unsigned int DigitalOutAddress = 10;

	CLA_AddDeviceSequencer(0, "OpticsFoundrySequencerV1", "192.168.0.112", 57978, true, 0, 100, 10, false, true, true, true);
	CLA_AddDeviceAnalogOut16bit(0, AnalogOutBoardStartAddress, 4, true, -10, 10);
	CLA_AddDeviceDigitalOut(0, DigitalOutAddress, 16);
	CLA_AddDeviceAD9854(0, AD98450Address, 2, 300000000, 1, 1);
	//CLA_AddDeviceAD9858(0, 652, 1200000000, 1);
	//CLA_AddDeviceAD9959(0, 21, 1000000000, 1, 0);
	CLA_Initialize();

	//CLA_SwitchDebugMode(true, "DebugSequencer");
	if (!CLA_IsReady()) {
		AddErrorMessage("Not all sequencers connected");
		CLA_Cleanup();
		return;
	}
	
	uint8_t* buffer = nullptr;
	Time starttime = Clock::now();
	CLA_GetCPUCommandErrorMessages(); 
	
	//This is the FPGA sequence that the CPU sequence will execute. It has two parts: initialization and the main loop.
	CLA_StartAssemblingSequence();
	CLA_SwitchDebugMode(true, "DebugSequencer");
	
	
	CLA_StartAssemblingSequence();

	bool DoInitialization = false;
	bool DoFastVCOLoop = true;
	if (DoInitialization) {
		CLA_SequencerStartAnalogInAcquisition(0, 0, 0, 0, 1, 0.1);
		//initialize devices
		CLA_SetStartFrequency(0, AD98450Address, 1000000.0);
		//CLA_SetPower(0, AD98450Address, 100.0);
		//CLA_SetVoltage(0, AnalogOutBoardStartAddress, 0.0);
		CLA_Wait_ms(0.00001); //wait for analog in acquisition to end
		CLA_SetDigitalOutput(0, DigitalOutAddress, 0, false);
		CLA_StartAssemblingNextSequence();
	}


	//The CPU sequence will modify the FPGA sequence. For that it needs to know the buffer positions of the commands in the FPGA sequence.
	unsigned long CycleStartBufferPosition;
	CLA_GetNextBufferPositionOfMasterSequencer(CycleStartBufferPosition);
	//set digital output to high to indicate end of FPGA sequence loop
	CLA_SetDigitalOutput(0, DigitalOutAddress, 0, true);
	CLA_SequencerStartAnalogInAcquisition(0, 0, 0, 0, 1, 0.1);
	//unsigned long SetVoltageBufferPosition;
	//CLA_GetNextBufferPositionOfMasterSequencer(SetVoltageBufferPosition);
	//CLA_SetVoltage(0, AnalogOutBoardStartAddress, 10.0);
	unsigned long SetFrequencyBufferPosition;
	CLA_GetNextBufferPositionOfMasterSequencer(SetFrequencyBufferPosition);
	CLA_SetFrequency(0, AD98450Address, 1000000.0);
	CLA_Wait_ms(0.00001); //wait for ADC to finish conversion
	//set digital output to low to indicate end of FPGA sequence loop
	CLA_SetDigitalOutput(0, DigitalOutAddress, 0, false);
	//send sequence to FPGA, but do not execute it yet
	CLA_SendSequence(); //sends sequence to FPGA, but does not execute it yet

	CLA_GetCPUCommandErrorMessages();
	CLA_StartAssemblingCPUCommandSequence();
	CLA_GetCPUCommandErrorMessages();
	CLA_AddCPUCommand("ExecuteFPGASequence(0);");
	CLA_AddCPUCommand("WaitTillSequenceFinished(0);");
	//CLA_AddCPUCommand("GetInputBufferValue(Input, 0);");
	//CLA_AddCPUCommand("Print(Input);"); //just for debug
	
	//CLA_AddCPUCommand(("ExecuteFPGASequence(" + std::to_string(CycleStartBufferPosition) + ");").c_str());
	//CLA_AddCPUCommand("ExecuteFPGASequence(0);");
	//CLA_AddCPUCommand("WaitTillSequenceFinished(0);");
	//CLA_AddCPUCommand("GetInputBufferValue(Input, 0);");

	if (DoFastVCOLoop) {
		CLA_AddCPUCommand("PrintFPGABuffer(70);");
		//CLA_AddCPUCommand(("RunFastVCOLoop(" + std::to_string(CycleStartBufferPosition) + "," + std::to_string(SetFrequencyBufferPosition) + ");").c_str());
		CLA_AddCPUCommand(("RunFastVCOLoop(0," + std::to_string(SetFrequencyBufferPosition) + ");").c_str());
		CLA_AddCPUCommand("PrintFPGABuffer(70);");
	}
	else {
		CLA_AddCPUCommand("LoopStart:");
		CLA_AddCPUCommand(("ExecuteFPGASequence(" + std::to_string(CycleStartBufferPosition) + ");").c_str());
		//CLA_AddCPUCommand("ExecuteFPGASequence(0);");
		//while FPGA sequence is running, use data of last run to calculate and set new frequency and voltage
		//CLA_AddCPUCommand("WaitTillSequenceFinished(0);");
		CLA_AddCPUCommand("GetInputBufferValue(Input, 0);");
		//CLA_AddCPUCommand(("SetAnalogOut(" + std::to_string(SetVoltageBufferPosition) + ",Input);").c_str());
		CLA_AddCPUCommand("Mul(ScaledInput, Input, 1.23);");
		CLA_AddCPUCommand("Add(FrequencyTuningWord, ScaledInput, 123);");
		CLA_AddCPUCommand(("SetAD9854Frequency(" + std::to_string(SetFrequencyBufferPosition) + ",FrequencyTuningWord);").c_str());
		CLA_AddCPUCommand("WaitTillSequenceFinished(0);");
		CLA_AddCPUCommand("JumpIfNotZero(ContinueExecution, LoopStart:);");
	}
	CLA_GetCPUCommandErrorMessages();

	CLA_ExecuteCPUCommandSequence(100); //execute the CPU command sequence, which will execute the FPGA sequence and modify it in a loop
	
	this_thread::sleep_for(1000ms);
	CLA_GetCPUCommandErrorMessages();

	CLA_StopCPUCommandSequence(); //Set "ContinueExecution" to false, so that the CPU command sequence stops at the next stop point 

	this_thread::sleep_for(1000ms);

	CLA_InterruptCPUCommandSequence(); //stop the CPU command sequence immediately, just in case the above didn't stop it
	CLA_GetCPUCommandErrorMessages();


	CLA_Cleanup();
}



void DemoDDSVCO() {

	cout << "Bare function API, using bool error return value" << endl;


	bool DemoSmartSequencer = false;

	if (!CLA_Create(/*InitializeAfx*/ true, /*InitializeAfxSocket*/ true)) {
		return; // Initialization failed
	}

	//the CPU sequence code needs the addresses on which devices are installed. Declare those here.
	unsigned int AD98450Address = 16;
	unsigned int AnalogInChannel = 0;
	unsigned int AnalogOutBoardStartAddress = 20;
	unsigned int DigitalOutAddress = 10;

	CLA_AddDeviceSequencer(0, "OpticsFoundrySequencerV1", "192.168.1.90", 7, true, 0, 100, 10, false, true, true, true);
	CLA_AddDeviceAnalogOut16bit(0, AnalogOutBoardStartAddress, 4, true, -10, 10);
	CLA_AddDeviceDigitalOut(0, DigitalOutAddress, 16);
	CLA_AddDeviceAD9854(0, AD98450Address, 2, 300000000, 1, 1);
	//CLA_AddDeviceAD9858(0, 652, 1200000000, 1);
	//CLA_AddDeviceAD9959(0, 21, 1000000000, 1, 0);
	CLA_Initialize();

	//CLA_SwitchDebugMode(true, "DebugSequencer");
	if (!CLA_IsReady()) {
		AddErrorMessage("Not all sequencers connected");
		CLA_Cleanup();
		return;
	}

	uint8_t* buffer = nullptr;
	Time starttime = Clock::now();
	CLA_GetCPUCommandErrorMessages();

	//This is the FPGA sequence that the CPU sequence will execute. It has two parts: initialization and the main loop.
	CLA_StartAssemblingSequence();
	CLA_SwitchDebugMode(true, "DebugSequencer");


	CLA_StartAssemblingSequence();

	bool DoInitialization = false;
	bool DoFastVCOLoop = true;
	if (DoInitialization) {
		CLA_SequencerStartAnalogInAcquisition(0, 0, 0, 0, 1, 0.1);
		//initialize devices
		CLA_SetStartFrequency(0, AD98450Address, 1000000.0);
		CLA_SetPower(0, AD98450Address, 100.0);
		//CLA_SetVoltage(0, AnalogOutBoardStartAddress, 0.0);
		CLA_SetDigitalOutput(0, DigitalOutAddress, 0, false);
		CLA_Wait_ms(0.02); //wait for ADC to finish conversion
	}

	//The Sequencer will run in a loop, so we need to set the start of the loop here.
	unsigned long CycleStartBufferPosition;
	CLA_GetNextBufferPositionOfMasterSequencer(CycleStartBufferPosition);
	//we reset the input memory pointer to zero in order to avoid the Zynq CPU constantly having to copy input data from BRAM to DRAM
	CLA_SequencerWriteInputMemory(/*Sequencer*/ 0, /*input_buf_mem_data*/0, /*write_next_address*/0, /*input_buf_mem_address*/0);
	//We start a single ADC acquisition
	CLA_SequencerStartAnalogInAcquisition(0, 0, 0, 0, 1, 0.1);
	//set digital output to high to indicate start of FPGA sequence loop
	CLA_SetDigitalOutput(0, DigitalOutAddress, 0, true);
	double Frequency = 80.0; //set the frequency to 80 MHz
	double SYSCLK = 300.0; //set the system clock to 300 MHz
	uint64_t FTW0 = (Frequency * (2 << 48)) / SYSCLK;
	uint8_t bit_shift = 0;
	/*
	Assuming the ADC provides 16 bits
	min frequency change: (1 << bit_shift) SYSCLK / (2<<48)     frequency range:  (1 << (bit_shift+16)) SYSCLK / (2<<48)
	
	2^48=	281,474,976,710,656	SYSCLCK	80000000
	bitshift	1<<bitshift	deltaf_min	deltaf_max
	0	1			2.84217E-07	0.018626451
	1	2			5.68434E-07	0.037252903
	2	4			1.13687E-06	0.074505806
	3	8			2.27374E-06	0.149011612
	4	16			4.54747E-06	0.298023224
	5	32			9.09495E-06	0.596046448
	6	64			1.81899E-05	1.192092896
	7	128			3.63798E-05	2.384185791
	8	256			7.27596E-05	4.768371582
	9	512			0.000145519	9.536743164
	10	1024		0.000291038	19.07348633
	11	2048		0.000582077	38.14697266
	12	4096		0.001164153	76.29394531
	13	8192		0.002328306	152.5878906
	14	16384		0.004656613	305.1757813
	15	32768		0.009313226	610.3515625
	16	65536		0.018626451	1220.703125
	17	131072		0.037252903	2441.40625
	18	262144		0.074505806	4882.8125
	19	524288		0.149011612	9765.625
	20	1048576		0.298023224	19531.25
	21	2097152		0.596046448	39062.5
	22	4194304		1.192092896	78125
	23	8388608		2.384185791	156250
	24	16777216	4.768371582	312500
	25	33554432	9.536743164	625000
	26	67108864	19.07348633	1250000
	27	134217728	38.14697266	2500000
	28	268435456	76.29394531	5000000
	29	536870912	152.5878906	10000000
	30	1073741824	305.1757813	20000000
	31	2147483648	610.3515625	40000000
	*/
	//convert ADC value of previous conversion into FTW.
	//for debugging commented out the next line
	CLA_Wait_ms(10);
	CLA_SequencerCalcAD9854FrequencyTuningWord(0, FTW0, bit_shift);//calc FTW and put FPGA into mode in which the FTW will be sent out over the next 6 bus cycles, which must be an AD9854 SetFrequency command.
	CLA_SetFrequency(0, AD98450Address, 1000000.0); //the frequency given here will automatically be replaced by the FTW that was just calculated
	//CLA_SetVoltage(0, AnalogOutBoardStartAddress, 10.0);
	//set digital output to low to indicate end of FPGA sequence loop
	CLA_Wait_ms(0.01); //wait for ADC to finish conversion (shorten as much as possible)
	CLA_SetDigitalOutput(0, DigitalOutAddress, 0, false);
	unsigned long CycleEndBufferPosition;
	CLA_GetNextBufferPositionOfMasterSequencer(CycleEndBufferPosition);
	//for debugging, commente out the next line
	CLA_Wait_ms(10);
	CLA_SequencerJumpBackward(0, CycleEndBufferPosition - CycleStartBufferPosition);
	//for debugging, added next line
	CLA_Wait_ms(10);
	CLA_ExecuteSequence(); //sends sequence to FPGA and executes it

	CLA_Cleanup();
}

void DemoWriteConfigEEPROM() {
	if (!InitializeSystem()) {
		return;
	}

	constexpr size_t MaxEEPROMPayloadBytes = 256;
	
	//const string model_name = "Backplane";
	//const double version = 0.16;
	//const string type = "1, power V0.22";
	
	//const string model_name = "DDSAD9959";
	//const double version = 0.09;
	//const string type = "";

	//const string model_name = "Sequencer";
	//const double version = 0.04;
	//const string type = "Z-turn V2";

	//const string model_name = "SerialPort";
	//const double version = 0.04;
	//const string type = "";

	//const string model_name = "DigitalOut";
	//const double version = 0.08;
	//const string type = "16 bit";

	const string model_name = "AnalogOut";
	const double version = 0.16;
	const string type = "";

	constexpr unsigned int SNSuffix = 0;

	constexpr uint8_t SequencerNr = 0;
	constexpr uint8_t RackNr = 1;
	constexpr uint8_t SlotNr = 1; //Slots: 0...11, Backplane: 12

	if (SNSuffix > 99) {
		cout << "EEPROM write skipped: serial number suffix " << SNSuffix
			<< " is out of range 00..99." << endl;
		return;
	}

	auto now = chrono::system_clock::now();
	time_t now_time = chrono::system_clock::to_time_t(now);
	tm local_time = {};
	localtime_s(&local_time, &now_time);

	ostringstream serial_stream;
	serial_stream << put_time(&local_time, "%Y%m%d%H%M%S")
		<< setw(2) << setfill('0') << SNSuffix;

	ostringstream json_stream;
	json_stream << "{\"Model\":\"" << model_name
		<< "\", \"Version\":" << fixed << setprecision(2) << version;
	if (type!="") json_stream << ", \"Type\":\"" << type << "\"";
	json_stream << ", \"SN\":\"" << serial_stream.str() << "\"}";
	const string json_payload = json_stream.str();

	if (json_payload.size() > MaxEEPROMPayloadBytes) {
		cout << "EEPROM write skipped: JSON payload length " << json_payload.size()
			<< " exceeds " << MaxEEPROMPayloadBytes << " bytes." << endl;
		return;
	}

	CLA_WriteConfigEEPROM(SequencerNr, RackNr, SlotNr, json_payload.c_str(), json_payload.size()+1);
}

void DemoReadConfigEEPROM() {
	if (!InitializeSystem()) {
		return;
	}
	
	/*
	//Demo: read one specific rack slot
	constexpr uint8_t SequencerNr = 0;
	constexpr uint8_t RackNr = 0;
	constexpr uint8_t SlotNr = 0;

	char buffer[256] = {};
	size_t length = sizeof(buffer);
	bool I2C_success;
	CLA_ReadConfigEEPROM(SequencerNr, RackNr, SlotNr, buffer, length, I2C_success);
	std::string read_data(buffer, length);
	cout << "Read from EEPROM: " << read_data << endl;
	cout << endl;
	*/

	//Read all slots
	//CLA_ReadConfiguration("c:\\data\\ConfigFromEEPROMs");

	//Demo: create configuration file from EEPROMS
	CLA_GetAutoConfigJSON("c:\\data\\ConfigFromEEPROMs");
}

void DemoDiscoverSequencers() {
	//Finds all OpticsFoundry sequencers on the local networks by UDP broadcast, e.g. to find the IP address to put into ControlHardwareConfig.json.
	//Doesn't need the hardware configuration. Needs sequencer firmware from 2026-11-26 on.
	//To find out which board is which: hold the USR button of one Z-turn board while this demo runs. That board answers
	//"USR button PRESSED" (sequencer firmware from 2026-11-28 on). Don't hold the button while switching the board on:
	//that resets its network settings to DHCP.
	char result[16384];
	size_t length = sizeof(result);
	if (!CLA_DiscoverSequencers(result, length, /*timeout_in_seconds*/ 1.0)) {
		cout << "Discovery failed: " << CLA_GetLastError() << endl;
		return;
	}
	if (length == 0) {
		cout << "No sequencer found." << endl;
		return;
	}
	cout << "Sequencers found:" << endl << result;
	if (strstr(result, "USR button PRESSED")) cout << "(The board whose USR button is held answers \"USR button PRESSED\".)" << endl;
	else cout << "(To identify a board, hold its USR button while running this demo.)" << endl;
}

void DemoCopySequencerFirmwareToSDCard() {
	//Creates an installer SD card with the firmware of sequencer 0: writes its firmware as BOOT.BIN onto the SD card in this
	//PC's card reader and removes a NOINSTALL file (with NOINSTALL, booting from the card only tests the firmware). Booting another Z-turn from that card (boot mode SD card: JP1 open, JP2 closed)
	//installs the firmware into its QSPI flash (about 50 s, LED blinking blue, until two short beeps); afterwards set both jumpers to closed. Needs sequencer firmware from 2026-11-26 on.
	const char* SDCardPath = "E:\\";  //root folder of the SD card (FAT32)
	if (!InitializeSystem()) {
		return;
	}
	cout << "Copying the firmware of sequencer 0 onto the SD card " << SDCardPath << endl;
	if (CLA_CopySequencerFirmwareToSDCard(/*SequencerNr*/ 0, SDCardPath)) cout << "Done. Eject the SD card safely before removing it." << endl;
	else cout << "Failed: " << CLA_GetLastError() << endl;
}

void DemoSequencerFirmwareInfo() {
	//Shows build date, boot mode and QSPI flash ID of the firmware running on sequencer 0 (needs sequencer firmware from 2026-11-26 on)
	if (!InitializeSystem()) {
		return;
	}
	char info[2048];
	size_t length = sizeof(info);
	if (CLA_GetSequencerFirmwareInfo(/*SequencerNr*/ 0, info, length)) cout << "Sequencer firmware: " << info << endl;
	else cout << "Could not read sequencer firmware info: " << CLA_GetLastError() << endl;
}

void DemoSequencerNetworkSettings() {
	//Shows and changes how the sequencer gets its IP address (needs sequencer firmware from 2026-11-27 on).
	//DHCP (factory setting): the sequencer gets its IP address from a DHCP server (e.g. the router of the network). Without DHCP server, e.g.
	//  when connected directly to a PC, it uses after 3 s a link-local address 169.254.x.y (always the same for one board), as a PC does.
	//Fixed IP: useful if the PC's network adapter has a fixed IP address, e.g. 192.168.1.1, and the sequencer shall be 192.168.1.10.
	//Changing the setting reboots the sequencer (about 10 s). Afterwards enter its new IP address in ControlHardwareConfig.json.
	//If the sequencer can't be reached any more: DemoDiscoverSequencers finds it even if its IP address is in another subnet; then set it
	//by its MAC address (SetDHCPByMAC or SetFixedIPByMAC below). Or hold the Z-turn USR button while switching the sequencer on, until it beeps twice: back to DHCP.
	enum class Action { ShowOnly, SetFixedIP, SetDHCP, SetFixedIPByMAC, SetDHCPByMAC };
	const Action action = Action::ShowOnly;        //choose what to do
	const char* FixedIP = "192.168.1.10";
	const char* Netmask = "255.255.255.0";
	const char* Gateway = "";                      //router address, needed only to reach the sequencer from other subnets; "" for none
	const char* MAC = "02:4F:46:4C:B5:52";         //for the ...ByMAC actions: the MAC address shown by DemoDiscoverSequencers

	DemoDiscoverSequencers();   //shows MAC address, IP address, netmask, gateway and IP source (DHCP, fixed or link-local) of all sequencers
	if ((action == Action::SetFixedIPByMAC) || (action == Action::SetDHCPByMAC)) {
		//by UDP broadcast: doesn't need ControlHardwareConfig.json and works also if the sequencer's IP address is in another subnet than the PC
		bool ok = (action == Action::SetFixedIPByMAC) ? CLA_SetSequencerFixedIPByMAC(MAC, FixedIP, Netmask, Gateway) : CLA_SetSequencerDHCPByMAC(MAC);
		if (ok) cout << "Network setting stored; the sequencer reboots." << endl;
		else cout << "Changing the network setting failed: " << CLA_GetLastError() << endl;
		return;
	}
	if (!InitializeSystem()) {
		return;
	}
	char info[1024];
	size_t length = sizeof(info);
	if (CLA_GetSequencerNetworkSettings(/*SequencerNr*/ 0, info, length)) cout << "Network settings of sequencer 0: " << info << endl;
	else cout << "Could not read the network settings: " << CLA_GetLastError() << endl;
	if (action == Action::ShowOnly) return;
	bool ok = (action == Action::SetFixedIP) ? CLA_SetSequencerFixedIP(/*SequencerNr*/ 0, FixedIP, Netmask, Gateway) : CLA_SetSequencerDHCP(/*SequencerNr*/ 0);
	if (ok) cout << "Network setting stored; the sequencer reboots. Enter its new IP address in ControlHardwareConfig.json." << endl;
	else cout << "Changing the network setting failed: " << CLA_GetLastError() << endl;
}

void DemoUpdateSequencerFirmware() {
	//Writes a new firmware boot image over Ethernet into the QSPI flash of sequencer 0, then reboots it (needs sequencer firmware from 2026-11-26 on).
	//The boot image is the BOOT.BIN created by Vitis "Create Boot Image".
	//If something goes wrong, the sequencer can still be booted from SD card or programmed via JTAG.
	const char* BootImageFileName = "C:\\OpticsFoundry\\OF_Sequencer_Zturn\\OF_Sequencer_Zturn_Vitis_2023.1\\OpticsFoundry_Seq_Zturn_App_system\\_ide\\bootimage\\BOOT.bin";
	constexpr bool RebootAfterUpdate = true;
	//Trial boot (sequencer firmware from 2026-11-27 on, both the running and the new one, and a valid backup image): the sequencer
	//boots the new firmware with a watchdog running, and CLA_RebootSequencerWithTrialBoot confirms it once it answers. If the new
	//firmware doesn't work, the sequencer falls back to its backup image by itself after 2 minutes.
	//Set this to false to reboot without trial (e.g. when installing older firmware, or if there is no backup image).
	constexpr bool UseTrialBoot = true;
	//The sequencer boots its backup image if the primary image is missing or can't be loaded (e.g. after an interrupted update),
	//or if a trial boot fails. Set this to true to write the same image also as backup image, after it has been confirmed.
	constexpr bool AlsoUpdateBackupImage = false;
	if (!InitializeSystem()) {
		return;
	}
	char info[2048];
	size_t length = sizeof(info);
	if (CLA_GetSequencerFirmwareInfo(/*SequencerNr*/ 0, info, length)) cout << "Sequencer firmware before update: " << info << endl;
	cout << "Writing " << BootImageFileName << " into the QSPI flash of the sequencer." << endl;
	cout << "This takes about a minute. Don't switch the sequencer off." << endl;
	auto start = chrono::steady_clock::now();
	if (!CLA_UpdateSequencerFirmware(/*SequencerNr*/ 0, BootImageFileName)) {
		cout << "Firmware update failed: " << CLA_GetLastError() << endl;
		return;
	}
	cout << "Firmware update successful (" << chrono::duration_cast<chrono::seconds>(chrono::steady_clock::now() - start).count() << " s)." << endl;
	if (!RebootAfterUpdate) return;
	if (!UseTrialBoot) {
		if (CLA_RebootSequencer(/*SequencerNr*/ 0)) cout << "Sequencer reboots. It is reachable again after about 10 s." << endl;
		else cout << "Reboot failed: " << CLA_GetLastError() << endl;
		return;
	}
	cout << "Rebooting the sequencer into the new firmware on trial, and confirming it once it answers." << endl;
	start = chrono::steady_clock::now();
	if (!CLA_RebootSequencerWithTrialBoot(/*SequencerNr*/ 0)) {
		cout << "Trial boot failed: " << CLA_GetLastError() << endl;
		return;
	}
	cout << "New firmware runs and is confirmed (" << chrono::duration_cast<chrono::seconds>(chrono::steady_clock::now() - start).count() << " s)." << endl;
	if (AlsoUpdateBackupImage) {
		//the reboot closed the connection
		CLA_Cleanup();
		if (!InitializeSystem()) {
			return;
		}
		cout << "Writing the same image as backup image." << endl;
		if (!CLA_UpdateSequencerBackupFirmware(/*SequencerNr*/ 0, BootImageFileName)) {
			cout << "Backup image update failed: " << CLA_GetLastError() << endl;
		}
	}
}

int main() {
	//DemoDiscoverSequencers();          //Finds all sequencers on the local networks and shows their MAC and IP addresses
	DemoSequencerSoundBuzzer();   //A very simple experimental sequence that just sounds the Z-turn's buzzer. Good as a first test. 
	//DemoReadConfigEEPROM();            //Reads the configuration EEPROMS of all connected devices and creates Python and C++ scripts that create the corresponding .json config file. The user can add details, such as DDS clock frequencies to these scripts, and then create the final config file.
	//DemoSequencerSingleRun();      //An experimental sequence that tests the core functionality of all devices.
	//DemoSequencerCyclicSequencing(); //A demonstration of FPGA clock cycle perfect cycling of experimental sequences, as it is nice to have to cycle optical clocks. This demo uses the same sequence as DemoSequencerSingleRun();
	
	//DemoWriteConfigEEPROM();           //A tool to write configuration EEPROMS
	//DemoPSI2CCommunication();         //Let Z-turn's programming system (PS = CPU + integrated ports) communicate with I2C devices connected to serial port board
	//DemoSmartSequencer();              //A demonstration of the simple interpreter programming language that is available on the Sequencer
	//DemoInterruptWaitTillEndOfSequence(); //Interrupts CLA_WaitTillEndOfSequence from another thread, as a "Stop" button would
	
	//DemoSequencerFirmwareInfo();       //Shows build date, boot mode and QSPI flash ID of the sequencer firmware
	//DemoSequencerNetworkSettings();    //Shows the network settings of the sequencer and sets a fixed IP address or DHCP
	//DemoUpdateSequencerFirmware();     //Writes a new firmware boot image over Ethernet into the sequencer's QSPI flash and reboots the sequencer
	//DemoCopySequencerFirmwareToSDCard(); //Creates an installer SD card with the sequencer's firmware, to set up another Z-turn board
	
	//Unfinished demos:
	//DemoDDSVCO();                      //Unfinished demo of the fast digital VCO capability of the sequencer.
	CLA_Cleanup();
	return 0;
}

#endif //API_CLASS

#endif	

#endif
