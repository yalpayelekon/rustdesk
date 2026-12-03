import 'package:flutter/material.dart';
import 'package:flutter_hbb/common.dart';
import 'package:flutter_hbb/common/shared_state.dart';
import 'package:flutter_hbb/common/widgets/setting_widgets.dart';
import 'package:flutter_hbb/common/widgets/toolbar.dart';
import 'package:flutter_hbb/consts.dart';
import 'package:flutter_hbb/generated_bridge.dart';
import 'package:flutter_hbb/models/input_model.dart';
import 'package:flutter_hbb/models/model.dart';
import 'package:flutter_hbb/models/platform_model.dart';
import 'package:flutter_hbb/models/shortcut_model.dart';
import 'package:flutter_test/flutter_test.dart' hide isWindows;
import 'package:get/get.dart';
import 'package:uuid/uuid.dart';

class _FakeBinding extends Fake implements RustdeskImpl {
  @override
  String translate(
          {required String name, required String locale, dynamic hint}) =>
      name;

  @override
  String mainGetBuildinOption({required String key, dynamic hint}) => '';

  @override
  String mainGetLocalOption({required String key, dynamic hint}) => '';

  @override
  String mainGetUserDefaultOption({required String key, dynamic hint}) => '';

  @override
  bool sessionGetToggleOptionSync(
          {required SessionID sessionId, required String arg, dynamic hint}) =>
      false;

  @override
  String? sessionGetReverseMouseWheelSync(
          {required SessionID sessionId, dynamic hint}) =>
      '';

  @override
  bool isDisableAccount({dynamic hint}) => false;

  @override
  bool mainHasFileClipboard({dynamic hint}) => true;

  @override
  bool mainCurrentIsWayland({dynamic hint}) => false;

  @override
  String mainGetDisplays({dynamic hint}) => '[]';

  @override
  int versionToNumber({required String v, dynamic hint}) => 10503;

  @override
  int peerGetSessionsCount(
          {required String id, required int connType, dynamic hint}) =>
      1;
}

class _FakeSession extends Fake implements FFI {
  @override
  final String id = 'test-peer';

  @override
  final SessionID sessionId = UuidValue(const Uuid().v4());

  @override
  bool closed = false;

  @override
  ConnType connType = ConnType.defaultConn;

  @override
  late final FfiModel ffiModel = FfiModel(WeakReference(this));

  @override
  late final ShortcutModel shortcutModel = ShortcutModel(WeakReference(this));

  @override
  late final QualityMonitorModel qualityMonitorModel =
      QualityMonitorModel(WeakReference(this));

  @override
  late final InputModel inputModel = InputModel(WeakReference(this));
}

void main() {
  setUp(() {
    platformFFI.setBindingForTesting(_FakeBinding());
  });

  test('Windows otherDefaultSettings keeps only essential display options', () {
    final keys = otherDefaultSettings().map((e) => e.$2).toList();
    if (isWindows) {
      expect(
        keys,
        equals([
          kOptionViewOnly,
          kOptionShowRemoteCursor,
          kOptionShowQualityMonitor,
          kOptionEnableFileCopyPaste,
          kOptionDisableClipboard,
          kOptionLockAfterSessionEnd,
        ]),
      );
      expect(keys, isNot(contains(kOptionDisableAudio)));
      expect(keys, isNot(contains(kOptionFollowRemoteCursor)));
      expect(keys, isNot(contains(kOptionFollowRemoteWindow)));
      expect(keys, isNot(contains(kOptionZoomCursor)));
      expect(keys, isNot(contains(kKeyReverseMouseWheel)));
      expect(keys, isNot(contains(kOptionSwapLeftRightMouse)));
    }
  });

  testWidgets(
      'Windows toolbar omits privacy mode, mute, reverse wheel, and swap mouse',
      (tester) async {
    final session = _FakeSession();
    initSharedStates(session.id);
    addTearDown(() => removeSharedStates(session.id));
    session.ffiModel.permissions['privacy_mode'] = true;
    session.ffiModel.permissions['audio'] = true;
    session.ffiModel.permissions['clipboard'] = true;
    session.ffiModel.permissions['file'] = true;
    session.ffiModel.pi.features.privacyMode = true;
    session.ffiModel.pi.platform = kPeerPlatformWindows;
    session.ffiModel.pi.version = '1.5.3';
    final state = ''.obs;

    await tester.pumpWidget(const MaterialApp(home: SizedBox()));
    final context = tester.element(find.byType(SizedBox));

    final privacyItems = toolbarPrivacyMode(state, context, session.id, session);
    final displayItems = await toolbarDisplayToggle(context, session.id, session);
    final keyboardItems = toolbarKeyboardToggles(session);

    if (isWindows) {
      expect(privacyItems, isEmpty);
      expect(
        displayItems.any((e) => (e.child as Text).data == 'Mute'),
        isFalse,
      );
      expect(
        displayItems.any((e) => (e.child as Text).data == 'Show quality monitor'),
        isTrue,
      );
      expect(
        keyboardItems.any((e) => (e.child as Text).data == 'Reverse mouse wheel'),
        isFalse,
      );
      expect(
        keyboardItems.any((e) => (e.child as Text).data == 'swap-left-right-mouse'),
        isFalse,
      );
    }
  });
}
