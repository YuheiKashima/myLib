/**

	@file      Node.h
	@brief
	@details   ~
	@author    Yuuhei Kashima
	@date      30.06.2025
	@copyright © Yuuhei Kashima, 2025. All right reserved.

**/

module;

#include <map>
#include <atomic>
#include <iterator>
#include <memory>
#include <mutex>
#include <source_location>
#include <thread>

export module myLib.Node;

export import myLib.ThreadPool;
export import myLib.Future;
import myLib.Logger;
import myLib.myLibException;

export namespace myLib {
	/**

		@class   Node
		@brief
		@details ~
		@tparam  Args -

	**/
	template<typename Arg>
	class Node :public std::enable_shared_from_this<Node<Arg>>, ThreadPool {
	public:
		Node() = default;

		Node(const Node&) = delete;
		Node(Node&&) = delete;
		Node& operator=(const Node&) = delete;
		Node& operator=(Node&&) = delete;

		virtual ~Node() = default;

		/**
			@brief 子ノード登録
			@param  _node -
			@retval       -
		**/
		size_t ConnectChildNode(const std::shared_ptr<Node<Arg>>& _node) {
			m_ChildPromiseMutex.lock();

			// 既に登録されている場合は登録しない
			for (const auto& [wpNode, promise] : m_ChildNodePromiseMap) {
				if (auto spNode = wpNode.lock(); spNode == _node) {
					myLib::Logger::Logger::Logging(myLib::Logger::ELoggingLevel::LOGLV_WARN, std::source_location::current(), "Node::ConnectChildNode() : Node is already registered.");
					return ShlinkExpiredChildNodes();
				}
			}

			myLib::Promise<Arg> promise;
			m_ChildNodePromiseMap.emplace(std::make_pair(std::weak_ptr<Node>(_node), promise));

			std::shared_ptr<Node<Arg>> self = std::static_pointer_cast<Node<Arg>>(Node<Arg>::shared_from_this());
			_node->ConnectParentNode(self, promise.get_Future());
			myLib::Logger::Logging(myLib::Logger::ELoggingLevel::LOGLV_INFO, std::source_location::current(), "Node::ConnectChildNode() : Node connected.");

			m_ChildPromiseMutex.unlock();

			return ShlinkExpiredChildNodes();
		}

		/**
			@brief 子ノード削除
			@param  _node -
			@retval       -
		**/
		size_t DisconnectChildNode(const std::shared_ptr<Node<Arg>>& _node) {
			m_ChildPromiseMutex.lock();

			for (auto itr = m_ChildNodePromiseMap.begin(); itr != m_ChildNodePromiseMap.end(); ++itr) {
				if (auto spNode = itr->first.lock(); spNode == _node) {
					m_ChildNodePromiseMap.erase(itr);

					std::shared_ptr<Node<Arg>> self = std::static_pointer_cast<Node<Arg>>(Node<Arg>::shared_from_this());
					_node->DisconnectParentNode(self);
					myLib::Logger::Logging(myLib::Logger::ELoggingLevel::LOGLV_INFO, std::source_location::current(), "Node::DisconnectChildNode() : Node disconnected.");
					return ShlinkExpiredChildNodes();
				}
			}

			m_ChildPromiseMutex.unlock();
			return ShlinkExpiredChildNodes();
		}

		/**
			@brief スレッドプールにタスクを登録
			@param _wakeupImmediately - 登録と同時にスレッドを起こすか
		**/
		void RegisterTask(bool _wakeupImmediately = true) override {
			ThreadPool::RegisterTask(_wakeupImmediately);
		}

		/**
			@brief タスク実行 RegisterTask()で_wakeupImmediatelyをfalseにした場合に使用
		**/
		void Run() {
			ThreadPool::WakeUp();
		}

	protected:

		/**
			@brief 親ノード登録
			@param _future -
		**/
		size_t ConnectParentNode(const std::shared_ptr<Node<Arg>>& _parent, const myLib::Future<Arg> _future) {
			m_ParentFutureMutex.lock();

			for (const auto& [wpNode, future] : m_ParentNodeFutureMap) {
				if (auto spNode = wpNode.lock(); spNode == _parent) {
					myLib::Logger::Logging(myLib::Logger::ELoggingLevel::LOGLV_WARN, std::source_location::current(), "Node::ConnectParentNode() : Node is already registered.");
					return ShlinkExpiredParentNodes();
				}
			}

			m_ParentNodeFutureMap.emplace(std::make_pair(std::weak_ptr<Node>(_parent), _future));
			m_ParentFutureMutex.unlock();

			return ShlinkExpiredParentNodes();
		}

		/**
			@brief 親ノード登録解除
			@param _future -
		**/
		size_t DisconnectParentNode(const std::shared_ptr<Node<Arg>>& _parent) {
			m_ParentFutureMutex.lock();

			for (auto itr = m_ParentNodeFutureMap.begin(); itr != m_ParentNodeFutureMap.end(); ++itr) {
				if (auto spNode = itr->first.lock(); spNode == _parent) {
					m_ParentNodeFutureMap.erase(itr);
					myLib::Logger::Logging(myLib::Logger::ELoggingLevel::LOGLV_INFO, std::source_location::current(), "Node::DisconnectParentNode() : Node disconnected.");
					return ShlinkExpiredParentNodes();
				}
			}

			m_ParentFutureMutex.unlock();
			return ShlinkExpiredParentNodes();
		}

		/**
			@brief Futureサイズを取得
			@retval  -
		**/
		size_t GetArgsCount() const {
			return m_ParentNodeFutureMap.size();
		}

		/**
			@brief IndexのFutureを待機し、内容を取得
			@param  _index -
			@retval        -
		**/
		Arg WaitFutureAndGetArgs(int32_t _index) {
			m_ParentFutureMutex.lock();

			ShlinkExpiredParentNodes();
			if (_index < 0 || m_ParentNodeFutureMap.size() <= _index)
				throw myLib::MyLibException(myLib::Logger::ELoggingLevel::LOGLV_ERROR, std::source_location::current(), "Node::WaitFutureAndGetArgs() : Index out of range.");

			auto itr = m_ParentNodeFutureMap.begin();
			std::advance(itr, _index);

			m_ParentFutureMutex.unlock();

			return itr->second.reserve();
		}

		/**
			@brief 事前処理(仮想関数)
		**/
		virtual void PreNodeProcess() {
			ShlinkExpiredChildNodes();
			ShlinkExpiredParentNodes();
			RegisterTaskConnectedNodes();
		}

		/**
			@brief メイン処理(純粋仮想関数)
		**/
		virtual Arg NodeExecute() = 0;

		/**
			@brief 事後処理(仮想関数)
		**/
		virtual void PostNodeProcess(Arg _args) {
			PromiseArgChildNode(_args);
		}

		/**
			@brief 子ノードにPromiseを送信
			@param _args -
		**/
		void PromiseArgChildNode(Arg _args) {
			std::lock_guard<std::mutex> lock(m_ChildPromiseMutex);
		}

	private:
		/**
			@brief スレッドプール継承実行処理
			@param _id -
		**/
		void Execute(std::thread::id _id) override {
			PreNodeProcess();
			PostNodeProcess(NodeExecute());
		}

		/**
			@brief 子ノードをThreadPoolにタスクを登録
		**/
		void RegisterTaskConnectedNodes() {
			std::lock_guard<std::mutex> lock(m_ChildPromiseMutex);
			for (auto& [wpNode, promise] : m_ChildNodePromiseMap) {
				if (auto spNode = wpNode.lock(); spNode) {
					spNode->RegisterTask(false);
				}
			}
			Run();
		}

		/**
			@brief 子ノードの弱参照が切れているものを削除
			@retval  - 更新後の子ノード数
		**/
		size_t ShlinkExpiredChildNodes() {
			std::lock_guard<std::mutex> lock(m_ChildPromiseMutex);
			std::erase_if(m_ChildNodePromiseMap, [](const auto& pair) {
				if (pair.first.expired()) {
					return true;
				}
				return false;
				});
		}

		/**
			@brief	親ノードの弱参照が切れているものを削除
			@retval  - 更新後の親ノード数
		**/
		size_t ShlinkExpiredParentNodes() {
			std::lock_guard<std::mutex> lock(m_ParentFutureMutex);
			std::erase_if(m_ParentNodeFutureMap, [](const auto& pair) {
				if (pair.first.expired()) {
					return true;
				}
				return false;
				});
		}

		std::atomic<size_t> m_CntConnectedParentNode{ 0 };

		std::recursive_mutex m_ParentFutureMutex;
		std::map<std::weak_ptr<Node>, myLib::Future<Arg>> m_ParentNodeFutureMap;

		std::recursive_mutex m_ChildPromiseMutex;
		std::map<std::weak_ptr<Node>, myLib::Promise<Arg>> m_ChildNodePromiseMap;
	};
}
