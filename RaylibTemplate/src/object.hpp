#pragma once

#include <vector>
#include <memory>
#include <string>
#include <algorithm>
#include <functional>
#include <assert.h>

namespace ci_ext
{

//-----------------------------------------------------------------------
// キャスト関連
//-----------------------------------------------------------------------
// weak_ptr から任意の型への shared_ptr へキャストします
template<typename T1, typename T2>
inline std::shared_ptr<T1> weak_to_shared(const std::weak_ptr<T2>& ptr)
{
  if (ptr.expired()) return std::shared_ptr<T1>();
  return std::static_pointer_cast<T1>(ptr.lock());
}
// weak_ptr から同じ型への shared_ptr へキャストします
template<typename T>
inline std::shared_ptr<T> weak_to_shared(const std::weak_ptr<T>& ptr)
{
  if (ptr.expired()) return std::shared_ptr<T>();
  return std::static_pointer_cast<T>(ptr.lock());
}
// shared_ptr から違う型への shared_ptr へキャストします
template<typename T1, typename T2>
inline std::shared_ptr<T1> shared_cast(const std::shared_ptr<T2>& ptr)
{
  return std::static_pointer_cast<T1>(ptr);
}

//-----------------------------------------------------------------------
// ベースオブジェクト
//-----------------------------------------------------------------------
class Object
{
public:
  enum class Status
  {
    null,    // 未定義
    run,     // 動作中
    sleep,   // 停止中、一定フレーム後 run に変化
    pause,   // ポーズ中（update() ではなく updatePause() が呼ばれる）
    destroy, // 破壊待ち
    dead,    // 削除
  };

  Object(
    const std::string& name,
    Status status = Status::run)
    :
    name_(name),
    status_(status),
    priority_(0),
    framecount_(0),
    hierarchyLevel_(1)
  {
    initID();
  }

  virtual ~Object() {}

//-----------------------------------------------------------------------
// 親にオブジェクトを追加
//-----------------------------------------------------------------------
  template<typename Ptr>
  std::weak_ptr<Object> insertToParent(Ptr* o)
  {
    auto parent = getParentPtr();
    if (parent.expired())
      assert(!"親のポインタがありません");
    parent.lock()->insertAsChild(o);
    return o->selfPtr();
  }
  template<typename Ptr>
  std::weak_ptr<Object> insertToParentPause(Ptr* o)
  {
    std::weak_ptr<Object> ret = insertToParent(o);
    o->pause();
    return ret;
  }
  template<typename Ptr>
  std::weak_ptr<Object> insertToParentSleep(Ptr* o, int framecount)
  {
    std::weak_ptr<Object> ret = insertToParent(o);
    o->sleep(framecount);
    return ret;
  }

//-----------------------------------------------------------------------
// 子にオブジェクトを追加
//-----------------------------------------------------------------------
  template<typename Ptr>
  std::weak_ptr<Object> insertAsChild(Ptr* p)
  {
    std::shared_ptr<Ptr> o(p);
    p->setWeakPtr(o);
    p->setParentPtr(selfPtr());
    p->hierarchyLevel_ = hierarchyLevel_ + 1;
    ins_.push_back(o);
    return o;
  }
  template<typename Ptr>
  std::weak_ptr<Object> insertAsChildPause(Ptr* o)
  {
    std::weak_ptr<Object> ret = insertAsChild(o);
    o->pause();
    return ret;
  }
  template<typename Ptr>
  std::weak_ptr<Object> insertAsChildSleep(Ptr* o, int framecount)
  {
    std::weak_ptr<Object> ret = insertAsChild(o);
    o->sleep(framecount);
    return ret;
  }

//-----------------------------------------------------------------------
// ポインタ関連
//-----------------------------------------------------------------------
  std::weak_ptr<Object> selfPtr() const { return selfPtr_; }
  void setWeakPtr(const std::weak_ptr<Object>& w) { selfPtr_ = w; }
  std::weak_ptr<Object> getParentPtr() const { return parentPtr_; }
  std::weak_ptr<Object> getRootObject() const
  {
    auto parent = getParentPtr();
    if (parent.expired()) return selfPtr();
    else return parent.lock()->getRootObject();
  }

//-----------------------------------------------------------------------
// オブジェクト取得関連
//-----------------------------------------------------------------------
  std::vector<std::weak_ptr<Object>> getChildren() const
  {
    std::vector<std::weak_ptr<Object>> ret;
    for (auto& child : children_)
      ret.push_back(child);
    return ret;
  }
  bool findObject(
    std::weak_ptr<Object> object,
    const std::vector<std::string>& findNames,
    const std::vector<std::string>& findNotNames) const
  {
    for (auto& name : findNames)
    {
      if (!object.lock()->findName(name)) continue;
      for (auto& name2 : findNotNames)
        if (object.lock()->findName(name2)) return false;
      return true;
    }
    return false;
  }
  std::vector<std::weak_ptr<Object>> getObjectsFromChildren(
    const std::vector<std::string>& objectNames1,
    const std::vector<std::string>& objectNotNames2 = {}) const
  {
    std::vector<std::weak_ptr<Object>> ret;
    for (auto& child : children_)
    {
      auto r = child->getObjectsFromChildren(objectNames1, objectNotNames2);
      ret.insert(ret.end(), r.begin(), r.end());
      if (findObject(child, objectNames1, objectNotNames2))
        ret.push_back(child);
    }
    return ret;
  }
  std::vector<std::weak_ptr<Object>> getObjectsFromRoot(
    const std::vector<std::string>& objectNames1,
    const std::vector<std::string>& objectNotNames2 = {}) const
  {
    std::vector<std::weak_ptr<Object>> ret;
    std::shared_ptr<Object> root = getRootObject().lock();
    for (auto& child : root->children_)
    {
      auto r = child->getObjectsFromChildren(objectNames1, objectNotNames2);
      ret.insert(ret.end(), r.begin(), r.end());
      if (findObject(child, objectNames1, objectNotNames2))
        ret.push_back(child);
    }
    return ret;
  }
  std::weak_ptr<Object> getObjectFromChildren(const std::string& objectName) const
  {
    for (auto& child : children_)
    {
      if (child->name() == objectName) return child;
      auto temp = child->getObjectFromChildren(objectName);
      if (!temp.expired()) return temp;
    }
    return std::weak_ptr<Object>();
  }
  std::weak_ptr<Object> getObjectFromRoot(const std::string& objectName) const
  {
    std::shared_ptr<Object> root = getRootObject().lock();
    for (auto& child : root->children_)
    {
      if (child->name() == objectName) return child;
      auto temp = child->getObjectFromChildren(objectName);
      if (!temp.expired()) return temp;
    }
    return std::weak_ptr<Object>();
  }
  std::weak_ptr<Object> getObjectFromChildren(int id) const
  {
    std::weak_ptr<Object> ret;
    if (ID() == id) return selfPtr();
    for (auto& child : children_)
    {
      ret = child->getObjectFromChildren(id);
      if (!ret.expired()) return ret;
    }
    return ret;
  }
  std::weak_ptr<Object> getObjectFromRoot(int id) const
  {
    auto root = getRootObject();
    return root.lock()->getObjectFromChildren(id);
  }

//-----------------------------------------------------------------------
// オブジェクト名前関連
//-----------------------------------------------------------------------
  bool matchingName(const std::string& name) const { return (name == name_); }
  bool findName(const std::string& name) const { return (name_.find(name) != std::string::npos); }
  std::string changeName(const std::string& newname) { std::string old = name_; name_ = newname; return old; }
  void appendName(const std::string& append) { name_ += append; }

//-----------------------------------------------------------------------
// オブジェクトID関連
//-----------------------------------------------------------------------
  bool matchingID(int id) const { return id_ == id; }
  int ID() const { return id_; }
  bool isSame(std::weak_ptr<Object>& w) const
  {
    auto temp = ci_ext::weak_to_shared(w);
    if (temp == nullptr) return false;
    return (temp->ID() == ID());
  }

//-----------------------------------------------------------------------
// オブジェクト破壊関連
//-----------------------------------------------------------------------
  virtual void kill()
  {
    status_ = Status::destroy;
    for (auto& child : children_)
      child->kill();
  }
  void killFromChildren(const std::string& name)
  {
    for (auto& child : children_)
      if (child->name() == name) child->kill();
  }
  void killFromRoot(const std::string& name)
  {
    auto root = getRootObject().lock();
    for (auto& child : root->children_)
      if (child->name() == name) child->kill();
  }
  void killFromChildren(const std::vector<std::string>& n1, const std::vector<std::string>& n2 = {})
  {
    for (auto& child : children_)
      if (findObject(child, n1, n2)) child->kill();
  }
  void killFromRoot(const std::vector<std::string>& n1, const std::vector<std::string>& n2 = {})
  {
    auto root = getRootObject().lock();
    for (auto& child : root->children_)
      if (findObject(child, n1, n2)) child->kill();
  }

//-----------------------------------------------------------------------
// オブジェクト動作開始
//-----------------------------------------------------------------------
  virtual void run() { status_ = Status::run; }
  virtual void runAll() { run(); for (auto& child : children_) child->runAll(); }
  void runFromChildren(const std::string& name)
  {
    for (auto& child : children_)
      if (child->name() == name) child->run();
  }
  void runFromRoot(const std::string& name)
  {
    auto root = getRootObject().lock();
    for (auto& child : root->children_)
      if (child->name() == name) child->run();
  }

//-----------------------------------------------------------------------
// オブジェクトをスリープ
//-----------------------------------------------------------------------
  virtual void sleep(int framecount) { status_ = Status::sleep; framecount_ = framecount; }
  void sleepAll(int framecount) { sleep(framecount); for (auto& child : children_) child->sleepAll(framecount); }

//-----------------------------------------------------------------------
// オブジェクトを停止
//-----------------------------------------------------------------------
  virtual void pause() { status_ = Status::pause; }
  void pauseAll() { pause(); for (auto& child : children_) child->pauseAll(); }
  virtual void resume() { status_ = Status::run; }

//-----------------------------------------------------------------------
// アクセサ
//-----------------------------------------------------------------------
  const std::string& name() const { return name_; }
  bool isDestroy()  const { return (status_ == Status::destroy); }
  bool isDead()     const { return (status_ == Status::dead); }
  bool isRunning()  const { return (status_ == Status::run); }
  bool isSleeping() const { return (status_ == Status::sleep); }
  bool isPause()    const { return (status_ == Status::pause); }
  Status status()   const { return status_; }
  int  priority()   const { return priority_; }
  void changePriority(int priority) { priority_ = priority; }
  int childrenCount() const { return (int)children_.size(); }

//-----------------------------------------------------------------------
// 比較用補助関数
//-----------------------------------------------------------------------
  static bool greaterPriority(const std::shared_ptr<Object>& a, const std::shared_ptr<Object>& b)
  { return a->priority() > b->priority(); }
  static bool lessPriority(const std::shared_ptr<Object>& a, const std::shared_ptr<Object>& b)
  { return a->priority() < b->priority(); }

//-----------------------------------------------------------------------
// メッセージ送信
//-----------------------------------------------------------------------
  virtual int postMsg(std::weak_ptr<Object>& receiver, const std::string& msg)
  { auto s = selfPtr(); return receiver.lock()->receiveMsg(s, msg); }
  virtual int receiveMsg(std::weak_ptr<Object>& sender, const std::string& msg) { return 0; }

//-----------------------------------------------------------------------
// render 関連
//-----------------------------------------------------------------------
  void renderWithChildren()
  {
    render();
    renderSelect();
  }
  virtual void render()        {}
  virtual void renderPause()   { render(); }
  virtual void renderSleep()   { render(); }
  virtual void renderDestroy() {}

//-----------------------------------------------------------------------
// update 関連
//-----------------------------------------------------------------------
  void updateWithChildren()
  {
    update();
    updateChildObjects();
  }
  virtual void update()        {}
  virtual void updatePause()   {}
  virtual void updateSleep()   {}
  virtual void updateDestroy() {}

//-----------------------------------------------------------------------
// 当たり判定用（ゲームPG用途に）
//-----------------------------------------------------------------------
  virtual void defenseHit(std::weak_ptr<ci_ext::Object>&) {}
  virtual void offenseHit(std::weak_ptr<ci_ext::Object>&) {}

//-----------------------------------------------------------------------
// 初期化（コンストラクタでは親子関係を構築できない仕様なので、
//         追加直後に呼ばれる init() の中で行う）
//-----------------------------------------------------------------------
  virtual void init() {}

private:
  std::weak_ptr<Object>                selfPtr_;
  std::weak_ptr<Object>                parentPtr_;
  std::vector<std::shared_ptr<Object>> children_;
  std::vector<std::shared_ptr<Object>> ins_;

  static int uid_;
  int        id_;
  int        priority_;
  std::string name_;
  int        hierarchyLevel_;
  int        framecount_;
  Status     status_;

  void setParentPtr(const std::weak_ptr<Object>& w) { parentPtr_ = w; }
  void initID() { ++uid_; id_ = uid_; }
  void awake() { if (--framecount_ < 0) resume(); }

  void updateWithChildrenNormal()  { update();        updateChildObjects(); }
  void updatePauseWithChildren()   { updatePause();   updateChildObjects(); }
  void updateSleepWithChildren()   { updateSleep(); awake(); updateChildObjects(); }
  void updateDestroyWithChildren() { status_ = Status::dead; updateDestroy(); updateChildObjects(); }
  void updateSelect()
  {
    switch (status())
    {
      case Status::run:     updateWithChildrenNormal();  break;
      case Status::pause:   updatePauseWithChildren();   break;
      case Status::sleep:   updateSleepWithChildren();   break;
      case Status::destroy: updateDestroyWithChildren(); break;
      default: break;
    }
  }
  void updateChildObjects()
  {
    for (auto& child : children_)
      child->updateSelect();
    children_.erase(
      std::remove_if(children_.begin(), children_.end(), std::mem_fn(&Object::isDead)),
      children_.end());
    insert();
  }
  void insert()
  {
    if (!ins_.empty())
    {
      children_.insert(children_.end(), ins_.begin(), ins_.end());
      for (auto& ins : ins_) ins->init();
    }
    ins_.clear();
  }

  void renderWithChildrenNormal()  { render();        renderChildObjects(); }
  void renderPauseWithChildren()   { renderPause();   renderChildObjects(); }
  void renderSleepWithChildren()   { renderSleep();   renderChildObjects(); }
  void renderDestroyWithChildren() { renderDestroy(); renderChildObjects(); }
  void renderSelect()
  {
    switch (status())
    {
      case Status::run:     renderWithChildrenNormal();  break;
      case Status::pause:   renderPauseWithChildren();   break;
      case Status::sleep:   renderSleepWithChildren();   break;
      case Status::destroy: renderDestroyWithChildren(); break;
      default: break;
    }
  }
  void renderChildObjects()
  {
    for (auto& child : children_)
      child->renderSelect();
  }
};

} // namespace ci_ext
