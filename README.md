# myLib

## C++20 モジュール

各コンポーネントは C++20 名前付きモジュール（`.ixx`）として提供されます。

| モジュール | プロジェクト | 依存（import） |
|---|---|---|
| `myLib.TimeStamp` | TimeStamp | - |
| `myLib.Logger` | Logger | TimeStamp |
| `myLib.myLibException` | myLibException | Logger（再エクスポート） |
| `myLib.Future` | Future | myLibException |
| `myLib.ThreadPool` | ThreadPool | Logger, TimeStamp |
| `myLib.Node` | Node | ThreadPool・Future（再エクスポート）, Logger, myLibException |
| `myLib.MemPtrHelper` | MemPtrHelper | - |
| `myLib.CPUSupportChecker` | CPUSupportChecker | - |
| `myLib.LineBuffer` | LineBuffer | CPUSupportChecker |
| `myLib.CPUPerfCounter` | CPUPerfCounter | MemPtrHelper（Boost が必要） |
| `myLib.InstantInput` | InstantInput | - |
| `myLib` | myLib | 上記すべてを再エクスポート |

```cpp
import myLib.Logger;   // 個別に使う場合
// import myLib;       // すべてまとめて使う場合
```

利用側プロジェクトからは、使うモジュールのプロジェクト（と、その依存先）を **プロジェクト参照** で追加してください。
Visual Studio が参照先の BMI（.ifc）を自動で渡し、ライブラリもリンクされます。
