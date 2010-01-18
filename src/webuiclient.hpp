#ifndef WEBUICLIENT_HPP
#define WEBUICLIENT_HPP

#include "io.hpp"
#include "boost/enable_shared_from_this.hpp"
#include <string>
#include "fileuploader.hpp"

class WebUIServer;
class UIPort;

class WebUIClient: public boost::enable_shared_from_this<WebUIClient>
{
	public:
		WebUIClient(ba::io_service& io, WebUIServer& server, UIPort& uiport);
		ba::ip::tcp::socket& Socket() { return socket_; }
		void Start();

	private:
		void OnContent(const bs::error_code& err);
		void OnHeader(const bs::error_code& err);
		void OnRequest();
		void DetachMe();
		void HandleCommand();
		void PageHeaderSent(const bs::error_code& err);
		void TransferComplete(const bs::error_code& err);
		void FileHeaderSent(const bs::error_code& err);
		void ServeFile();

		enum {REQUEST_SIZE = 16 * 1024};
		enum {ALIVE_TIME = 60};
		ba::ip::tcp::socket socket_;
		WebUIServer& server_;
		UIPort& uiport_;

		
		ba::streambuf request_;
		ba::streambuf response_;
		std::vector<char> content_;
		bool keepAlive_;
		std::string object_;
		FileUploader uploader_;
		boost::intmax_t fileOffset_;
		boost::intmax_t fileLength_;
		uint contentLength_;

};

#endif //WEBUICLIENT_HPP
