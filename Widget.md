## 简介
状态是什么？状态该放在哪里？
	**状态是会变化，并且会影响界面或交互的数据**。
	下图中，有一个布尔值 active，它为true时，页面显示绿色Active。为false时，显示灰色Inactive，颜色和文字可以从同一个值算出来。
	这就是Flutter的声明式思路。build根据当前的数据描述界面。点击后，事件回调改数据。setState通知Flutter安排重建。等build再执行时，颜色和文字就会一起反映新值。
		![[Pasted image 20261203215351.png]]
	那么这个由谁来管理呢？
1. Widget自己管：只有自己读写这份状态。
	1. example：点击变色是组件自己的交互效果，active放在盒子的state中。
2. 父Widget管：父组件要读取+修改这个值，或者多个组件要共享它。
	1. example：盒子要显示选中颜色，页面也要统计选中数量。父组件保存选中状态，盒子把点击事件通过回调告诉父组件。
3. 混合管理：一次交互涉及多份状态，各有各的使用范围。
	1. example：父组件管理是否选中，盒子自己管理，如手指按住是否显示边框等等。

对于一个状态放在哪里，我们可以问自己：谁需要读取或修改这个值。只有自己需要，就放组件内部。几个组件要共享，就放到它们最近的共同父组件。一项交互里有几个不同的值，就逐个判断归属。

## Widget管理自身状态
<p align="left"></p>即组件自己保存会变的数据，自己处理操作，再根据新数据更新自己的显示。
example：一个盒子点一下变绿，再点一下变灰。只要这个颜色变化是盒子自己的交互效果，就可以让盒子自己管理。
Flutter把组件的配置和会变化的数据放在两个对象里。

| 对象或方法 | 负责什么 | 在盒子里的对应代码 |
| --- | --- | --- |
| `StatefulWidget` | 定义组件及其配置 | `TapboxA` |
| `createState()` | 告诉 Flutter 要为这个组件创建哪种 `State` | `_TapboxAState()` |
| `State<T>` | 保存会变的值，处理事件，描述界面 | `_TapboxAState` 中的 `_active`、`_handleTap` 和 `build` |
| `setState()` | 同步执行状态修改，并通知 Flutter 安排重建 | 点击时翻转 `_active` |
| `build()` | 根据当前状态生成界面描述 | 读取 `_active`，决定颜色和文字 |

例如，我们现在要实现一个TapboxA，启动时是灰盒子，点一下变绿，再点一下变灰。

```
import 'package:flutter/material.dart';

void main() {
  runApp(const MaterialApp(
    home: Scaffold(
      body: Center(child: TapboxA()),
    ),
  ));
}

class TapboxA extends StatefulWidget {
  const TapboxA({super.key});

  @override
  State<TapboxA> createState() => _TapboxAState();
}

class _TapboxAState extends State<TapboxA> {
  bool _active = false; // 初始未激活，所以先显示灰色。

  void _handleTap() {
    setState(() {
      _active = !_active; // false 变 true，true 变 false。
    });
  }

  @override
  Widget build(BuildContext context) {
    return GestureDetector(
      onTap: _handleTap, // 把函数交给 Flutter，等用户点击时再调用。
      child: Container(
        width: 200,
        height: 200,
        alignment: Alignment.center,
        decoration: BoxDecoration(
          color: _active ? Colors.lightGreen[700] : Colors.grey[600],
        ),
        child: Text(
          _active ? 'Active' : 'Inactive',
          style: const TextStyle(fontSize: 32, color: Colors.white),
        ),
      ),
    );
  }
}
```

1. 第一次显示：Flutter创建_TapboxAState，这时_active是false。build读到它，选出灰色和Inactive。
2. 用户点击：GestureDetector识别到点击，调用_handleTap。
3. 状态改变：setState里的赋值立即执行，active变成true。Flutter随后安排这个组件重建。
4. 界面更新：build读到true，显示绿色和active，下一次点击走同一条路线。

微北洋示例：
打开食堂首页的「筛选菜品」，点一下「收起」，再点「展开」。和盒子一样，这里也有一个布尔值控制几处显示。盒子里的 `_active` 表示是否激活，食堂页里的 `_filtersExpanded` 表示筛选区是否展开。

```
// _CanteenPageState 里的字段，默认展开。
var _filtersExpanded = true;

// _filters() 中的按钮，节选。
TextButton.icon(
  onPressed: () {
    setState(() => _filtersExpanded = !_filtersExpanded);
  },
  icon: Icon(_filtersExpanded ? Icons.expand_less : Icons.expand_more),
  label: Text(_filtersExpanded ? '收起' : '展开'),
)
```

|顺着代码找|盒子 TapboxA|微北洋食堂页|
|---|---|---|
|谁存状态|`_TapboxAState`|`_CanteenPageState`|
|存的是什么|`_active`|`_filtersExpanded`|
|谁触发修改|盒子的 `onTap`|按钮的 `onPressed`|
|哪些地方读取|底色、文字|箭头、按钮文案、筛选控件是否显示|

## 父Widget管理子Widget的状态

上一节中，盒子自己保存active，点一下自己就能修改。现在加一个需求：盒子上方也要显示**已激活**或者**未激活**。此时，上方的文字和下面盒子的颜色都依赖active，就可以把它放进两者共同的父组件中，这叫状态提升。

父子之间有两条线：
- 数据向下传。父组件把当前的active作为参数交给盒子，盒子按这个值决定颜色和文字。
- 事件向上传。父组件传给盒子一个onChange函数。盒子被点到时，调用这个函数，把新值告诉父组件，父组件用setState更新active，重建时再把值传递下去。
所以，在这个例子中，父组件用StatefulWidget，由它的State保存active。子组件TapboxB用StatelessWidget，每次build都读父组件传来的当前值。StatelessWidget可以响应点击，也可以随父组件传来的新参数显示。
```
import 'package:flutter/material.dart';

void main() {
  runApp(const MaterialApp(
    home: Scaffold(
      body: Center(child: ParentWidget()),
    ),
  ));
}

class ParentWidget extends StatefulWidget {
  const ParentWidget({super.key});

  @override
  State<ParentWidget> createState() => _ParentWidgetState();
}

class _ParentWidgetState extends State<ParentWidget> {
  bool _active = false; // 选中状态由父组件保存。

  void _handleTapboxChanged(bool newValue) {
    setState(() {
      _active = newValue; // 父组件收到新值后更新状态。
    });
  }

  @override
  Widget build(BuildContext context) {
    return Column(
      mainAxisSize: MainAxisSize.min,
      children: [
        Text(_active ? '当前：已激活' : '当前：未激活'),
        const SizedBox(height: 12),
        TapboxB(
          active: _active,                  // 把当前值传下去。
          onChanged: _handleTapboxChanged,   // 把回调函数也传下去。
        ),
      ],
    );
  }
}

class TapboxB extends StatelessWidget {
  const TapboxB({
    super.key,
    required this.active,
    required this.onChanged,
  });

  final bool active;
  final ValueChanged<bool> onChanged;

  @override
  Widget build(BuildContext context) {
    return GestureDetector(
      onTap: () => onChanged(!active), // 点击后，把建议的新值传上去。
      child: Container(
        width: 200,
        height: 200,
        alignment: Alignment.center,
        color: active ? Colors.lightGreen[700] : Colors.grey[600],
        child: Text(
          active ? 'Active' : 'Inactive',
          style: const TextStyle(fontSize: 32, color: Colors.white),
        ),
      ),
    );
  }
}
```

点击一次后：
1. 父组件先给初始值。active默认是false，所以顶部显示未激活。传给盒子的active也是false。
2. 子组件报告操作。点盒子后，!active算出来是true，然后执行onChanged(true)。
3. 父组件接过来改值。这个回调指向父组件的handleTapboxChanged，所以真正的赋值发生在父组件的setState中。
4. 父组件把新值传回去。重建时，顶部文字读到active== true，子组件也收到active=true，于是两处一起变化。

微北洋示例：
食堂页许愿界面：**顶部标题、页面内容、底栏选中项**。三处都由食堂页面保存的同一个 `_tabIndex` 决定。
父组件：
**先看父组件 `CanteenPage` 怎么传。**

```
bottomNavigationBar: CanteenNavigationBar(
  index: _tabIndex,
  onSelected: _selectTab,
),
```

`_tabIndex` 相当于盒子例子里的 `_active`，只是这里存的是当前页面的编号。`_selectTab` 相当于 `_handleTapboxChanged`，负责在父组件里调用 `setState`，修改 `_tabIndex`。
**再看子组件 `CanteenNavigationBar` 怎么接。**

```
final int index;
final ValueChanged<int> onSelected;

// build 中传给 Flutter 的 NavigationBar
selectedIndex: index,
onDestinationSelected: onSelected,
```

底栏拿 `index` 决定高亮哪一项。用户点「许愿」时，Flutter 的 `NavigationBar` 把下标 `1` 交给 `onSelected`，也就是父组件传下来的 `_selectTab`。父组件改完 `_tabIndex`，标题、`IndexedStack` 和底栏就都读到了 `1`。


## 混合状态管理

混合状态管理，就是同一个组件用到的几份状态，可以由父组件和自己管理。
拿TapboxC来说，盒子上有两个效果：
1. 底色表示是否选中。父组件可能要统计选中数量，也可能要提供全部取消操作。所以由父组件来保存active，再把当前值传给盒子。
2. 边框表示手指是否正在按着。这是盒子自己的即时反馈，由盒子的State保存highlight。按下显示，抬手或取消时隐藏。
**TapboxB 的选中状态还是由父组件管理。现在给盒子加一个按住时亮边框的效果，盒子才需要自己的 `State`。** 所以 `TapboxC` 变成了 `StatefulWidget`，底色却仍然从父组件传来的 `active` 读取。

```
import 'package:flutter/material.dart';

void main() {
  runApp(const MaterialApp(
    home: Scaffold(
      body: Center(child: ParentWidgetC()),
    ),
  ));
}

class ParentWidgetC extends StatefulWidget {
  const ParentWidgetC({super.key});

  @override
  State<ParentWidgetC> createState() => _ParentWidgetCState();
}

class _ParentWidgetCState extends State<ParentWidgetC> {
  bool _active = false; // 父组件保存选中状态。

  void _handleTapboxChanged(bool newValue) {
    setState(() {
      _active = newValue;
    });
  }

  @override
  Widget build(BuildContext context) {
    return TapboxC(
      active: _active,
      onChanged: _handleTapboxChanged,
    );
  }
}

class TapboxC extends StatefulWidget {
  const TapboxC({
    super.key,
    required this.active,
    required this.onChanged,
  });

  final bool active;
  final ValueChanged<bool> onChanged;

  @override
  State<TapboxC> createState() => _TapboxCState();
}

class _TapboxCState extends State<TapboxC> {
  bool _highlight = false; // 子组件保存按压反馈。

  void _setHighlight(bool value) {
    setState(() {
      _highlight = value;
    });
  }

  @override
  Widget build(BuildContext context) {
    return GestureDetector(
      onTapDown: (_) => _setHighlight(true),  // 按下，显示边框。
      onTapUp: (_) => _setHighlight(false),   // 抬起，隐藏边框。
      onTapCancel: () => _setHighlight(false), // 点击取消，也要隐藏。
      onTap: () => widget.onChanged(!widget.active), // 完成点击，通知父组件。
      child: Container(
        width: 200,
        height: 200,
        alignment: Alignment.center,
        decoration: BoxDecoration(
          color: widget.active ? Colors.lightGreen[700] : Colors.grey[600],
          border: _highlight
              ? Border.all(color: Colors.green.shade900, width: 6)
              : null,
        ),
        child: Text(
          widget.active ? 'Active' : 'Inactive',
          style: const TextStyle(fontSize: 32, color: Colors.white),
        ),
      ),
    );
  }
}
```

按一次盒子时：
1. 按住时，子组件改边框。`onTapDown` 把 `_highlight` 改成 `true`，子组件重建并画出边框。此时底色仍由原来的 `widget.active` 决定。
2. 正常太抬手时，边框收起，点击生效。`onTapUp` 清除高亮。随后 `onTap` 调用 `widget.onChanged(!widget.active)`。父组件改 `_active` 后，重建时把新值传下来，盒子就换底色。
3. 拖动导致点击取消时，只清除边框。例如按住盒子后，在抬手前拖动足够远，使这次手势被判定为取消。此时走 `onTapCancel`，底色保持原样。漏写这个回调，就可能让边框留在屏幕上。


## 全局状态管理
上一节中，父组件和子组件离得近，可以通过参数和回调交换数据。但是换个场景：**用户在设置页切换语言，首页和其他页面都要显示新语言。** 这些页面可能分属不同路由。如果逐层传参数和回调，中间很多组件都要负责转交自己用不到的数据。这时，可以让**一份共享状态由一个对象保存，需要它的页面直接读取，需要跟着变的界面订阅它**。“全局”说的是这份状态的使用范围。语言设置可以覆盖整个 App，某项业务的数据也可以只覆盖用到它的几个页面。

教材提了两类办法：
- **事件总线**用来广播“发生了什么”。设置页发出「语言已切换」事件，已经订阅的页面收到后更新。订阅需要在退出时取消。之后才打开的页面，也要能从某个地方读到**当前语言**。
- **Provider 等状态管理方案**可以让多个页面访问**同一个状态对象**。页面既能读取当前值，也能订阅以后的变化。

设置页面切换语言实现：
这个例子让首页和设置页的文字跟随同一个语言开关。先在 Flutter 项目目录运行 `flutter pub add provider`，再把代码放进 `lib/main.dart`。

```
import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

void main() {
  runApp(
    ChangeNotifierProvider(
      create: (_) => LanguageSettings(), // 给两个页面提供同一个对象。
      child: const MaterialApp(home: HomePage()),
    ),
  );
}

class LanguageSettings extends ChangeNotifier {
  bool _isEnglish = false;
  bool get isEnglish => _isEnglish;

  void setEnglish(bool value) {
    if (_isEnglish == value) return;

    _isEnglish = value;
    notifyListeners(); // 改完数据，再通知订阅者。
  }
}

class HomePage extends StatelessWidget {
  const HomePage({super.key});

  @override
  Widget build(BuildContext context) {
    final english = context.watch<LanguageSettings>().isEnglish;

    return Scaffold(
      appBar: AppBar(title: Text(english ? 'Home' : '首页')),
      body: Center(
        child: FilledButton(
          onPressed: () => Navigator.of(context).push<void>(
            MaterialPageRoute(builder: (_) => const SettingsPage()),
          ),
          child: Text(english ? 'Open settings' : '打开设置'),
        ),
      ),
    );
  }
}

class SettingsPage extends StatelessWidget {
  const SettingsPage({super.key});

  @override
  Widget build(BuildContext context) {
    final english = context.select<LanguageSettings, bool>(
      (settings) => settings.isEnglish,
    );

    return Scaffold(
      appBar: AppBar(title: Text(english ? 'Settings' : '设置')),
      body: SwitchListTile(
        title: Text(english ? 'Use English' : '使用英语'),
        value: english,
        onChanged: (value) {
          context.read<LanguageSettings>().setEnglish(value);
        },
      ),
    );
  }
}
```
按一次开关：
1. 设置页发起修改。`context.read<LanguageSettings>()` 找到共享对象，调用 `setEnglish(true)`。
2. 对象改值并发通知。`LanguageSettings` 先把 `_isEnglish` 改为 `true`，再调用 `notifyListeners()`。
3. 订阅者读到新值。设置页的 `select` 看到 `isEnglish` 变了，标题显示 `Settings`。返回首页时，首页从同一个对象读出 `true`，标题显示 `Home`。
