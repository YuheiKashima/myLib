module;

#include <filesystem>
#include <fstream>
#include <functional>
#include <format>
#include <map>
#include <mutex>
#include <stdexcept>
#include <string>

module myLib.Logger;

import myLib.TimeStamp;

using namespace myLib;
using namespace std;

const std::map<Logger::ELoggingLevel, std::string> Logger::ms_LoglevelStrMap = {
	{Logger::ELoggingLevel::LOGLV_TRACE,"[Trace]"},
	{Logger::ELoggingLevel::LOGLV_DEBUG,"[Debug]"},
	{Logger::ELoggingLevel::LOGLV_INFO,"[Info]"},
	{Logger::ELoggingLevel::LOGLV_WARN,"[Warning]"},
	{Logger::ELoggingLevel::LOGLV_ERROR,"[Error]"},
	{Logger::ELoggingLevel::LOGLV_FATAL,"[Fatal]"}
};
ofstream Logger::ms_LogStream;
string Logger::ms_LogColorString = {};
function<void(const string)> Logger::ms_LogOutputFunc;
recursive_mutex Logger::ms_LogMutex;

/**
	@fn    Open
	@brief ログファイルを作成、記録を開始する
	@param _logFileName -Log_作成ログファイル名_作成日時.log
**/
void Logger::Open(const string _logFileName) {
	ms_LogStream.close();

	filesystem::create_directory("Log");
	string fileName = format("Log/Log_{}_{}.log", _logFileName, TimeStamp::GetTime_str());
	ofstream ofFile(fileName, ios::out);
	if (!ofFile)throw runtime_error("Log file could not be created.");

	ms_LogStream = move(ofFile);
}
