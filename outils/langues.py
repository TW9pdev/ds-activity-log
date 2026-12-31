#!/usr/bin/env python3
"""Textes de l'application dans toutes les langues. Crée application/source/textes.h et textes.cpp ; donne aussi
les caractères utilisés à dessiner_ecrans.py. Une ligne par texte, dans l'ordre de CLES ; « | » sépare plusieurs textes,
« \\n » force un retour à la ligne, %d et %s sont remplacés par l'application."""
import pathlib, re, sys
CLES = """TITRE UTILS TEMPS STATS LOGI QUITTER RETOUR CLASSEMENT ORDRE F_TOTAL F_MOYEN F_PREMIERE F_DERNIERE LISTE GRAPHIQUE AUJ
PERIODES CETTE CHOISI JUSQUA AUCUN CHOISIR TOTAL LOGICIELS SEMAINE JOURS MOIS INITIALES DATE ANNEE UNITES RANG CRITERES PROPRIO LECTURE
BOUTONS AJOUTS M_GARDE M_RETRAIT M_ECHEC M_REFUS M_HORLOGE M_DATES M_ILLISIBLE M_CHRONO M_PERDUES M_MANQUE M_ATTENTE M_GROS M_VIDE LANGUE""".split()
# nombre de morceaux attendus quand il y en a plusieurs
PARTS = dict(PERIODES=4, CETTE=3, CHOISI=4, JUSQUA=4, LOGICIELS=2, SEMAINE=2, JOURS=7, MOIS=12, INITIALES=12, DATE=1, ANNEE=2, UNITES=2, CRITERES=5, PROPRIO=2, BOUTONS=8, AJOUTS=2, LANGUE=2)
# code, nom affiché, numéro de langue de la console (0-7) et de TWiLight Menu++
LANGUES = [('ja','日本語',0,0),('en','English',1,1),('fr','Français',2,2),('de','Deutsch',3,3),('it','Italiano',4,4),('es','Español',5,5),('zh','简体中文',6,6),('ko','한국어',7,7),
    ('pl','Polski',-1,9),('pt','Português',-1,10),('ru','Русский',-1,11),('sv','Svenska',-1,12),('tr','Türkçe',-1,14),('nl','Nederlands',-1,19)]
T = {}
T['fr'] = """Journal d'activité
Nbre d'utilisations
Temps de jeu
Statistiques
Ma logithèque
START : Retourner au menu
Retour
Classement
Ordre
Temps de jeu total
Tps de jeu moyen
Première utilisation
Dernière utilisation
Liste
Graphique
Aujourd'hui
Jours|Semaines|Mois|Années
Cette semaine|Ce mois-ci|Cette année
Jour sélectionné :|Semaine sélectionnée :|Mois sélectionné :|Année sélectionnée :
Jusqu'à ce jour :|Jusqu'à cette semaine :|Jusqu'à ce mois :|Jusqu'à cette année :
Aucun logiciel utilisé
Choisissez un logiciel.
Total %s
%d logiciel|%d logiciels
du %s|au %s
lun|mar|mer|jeu|ven|sam|dim
Janvier|Février|Mars|Avril|Mai|Juin|Juillet|Août|Septembre|Octobre|Novembre|Décembre
J|F|M|A|M|J|J|A|S|O|N|D
j/m/a
%d|ma
min|h
n° %d
Nombre d'utilisations|Temps de jeu total|Temps de jeu moyen|Première utilisation|Dernière utilisation
Activités de %s|Mes activités
Lecture du journal…
Oui|Non|Plus tard|Remettre|Retirer|Annuler|Fermer|Suivant
Un logiciel a été ajouté|%d logiciels ont été ajoutés
La carte SD n'a pas pu être écrite.\\nCe changement ne sera pas gardé.
Retirer ce logiciel de la logithèque ?\\nSon temps de jeu reste compté.\\nIl reviendra si vous y rejouez.
La carte SD n'a pas pu être écrite.\\nRien n'est perdu : la question reviendra à la prochaine ouverture.
Ne plus demander ?\\nLe journal repart sans ces parties. Leur copie reste sur la carte, dans un fichier à part.
La date de la console est fausse.\\nLes Statistiques ne peuvent pas être justes. Réglez la date dans les paramètres de la console.
Parties avec une date impossible : %d.\\nL'horloge était déréglée. Ignorer leur date ? Leur temps reste dans les totaux, mais plus dans les Statistiques.
Carte SD illisible.\\nRelancez l'application depuis TWiLight Menu++.
Le chronomètre n'est pas installé : le temps de jeu n'est pas enregistré.\\nRecopiez le dossier _nds du journal sur la carte SD (à refaire après une mise à jour de TWiLight Menu++).
La carte SD est pleine ou bloquée.\\nParties qui n'ont pas pu être gardées : %d.\\nLibérez de la place sur la carte, puis relancez un jeu.
Le journal est abîmé ou effacé.\\nParties manquantes : %d.\\nLa copie de secours les a gardées. Les remettre ?
La carte SD est pleine ou bloquée.\\nVos dernières parties sont gardées à part, mais la place est comptée. Libérez de la place, puis relancez un jeu.
Le journal est très gros : les dernières parties n'ont pas toutes pu être lues.\\nRien n'est perdu sur la carte.
Aucune partie enregistrée.\\nLancez un jeu depuis TWiLight Menu++ : son temps de jeu apparaîtra ici.
Langue|Automatique"""
T['en'] = """Activity Log
No. Times Played
Play Time
Daily Records
Software Library
START: Return to Menu
Back
Charts
Sort
Total Time Played
Average Play Time
First Played
Last Played
List
Graph
Today
Daily|Weekly|Monthly|Yearly
This Week|This Month|This Year
Selected day:|Selected week:|Selected month:|Selected year:
Up to this day:|Up to this week:|Up to this month:|Up to this year:
No software used
Choose a title.
Total %s
%d title|%d titles
%s|to %s
Mon|Tue|Wed|Thu|Fri|Sat|Sun
January|February|March|April|May|June|July|August|September|October|November|December
J|F|M|A|M|J|J|A|S|O|N|D
j/m/a
%d|ma
min|h
No. %d
No. Times Played|Total Time Played|Average Play Time|First Played|Last Played
%s's Records|My Records
Reading the log…
Yes|No|Later|Restore|Remove|Cancel|Close|Next
One title has been added|%d titles have been added
The SD card could not be written.\\nThis change will not be kept.
Remove this title from the library?\\nIts play time is still counted.\\nIt will come back if you play it again.
The SD card could not be written.\\nNothing is lost: you will be asked again next time.
Stop asking?\\nThe log will continue without these sessions. Their copy stays on the card in a separate file.
The system date is wrong.\\nDaily Records cannot be accurate. Set the date in the system settings.
Sessions with an impossible date: %d.\\nThe clock was wrong. Ignore their date? Their play time stays in the totals, but not in Daily Records.
The SD card cannot be read.\\nStart the application again from TWiLight Menu++.
The timer is not installed: play time is not being recorded.\\nCopy the log's _nds folder to the SD card again (also after each TWiLight Menu++ update).
The SD card is full or locked.\\nSessions that could not be saved: %d.\\nFree up some space, then start a game again.
The log is damaged or was erased.\\nMissing sessions: %d.\\nThe backup still has them. Restore them?
The SD card is full or locked.\\nYour latest sessions are kept aside, but space there is limited. Free up some space, then start a game again.
The log is very large: some of the latest sessions could not be read.\\nNothing is lost on the card.
No sessions recorded.\\nStart a game from TWiLight Menu++: its play time will appear here.
Language|Automatic"""
T['de'] = """Aktivitätslog
Anzahl der Starts
Spielzeit
Statistiken
Softwarealbum
START: Zurück zum Menü
Zurück
Rangliste
Sortieren
Gesamtspielzeit
Ø Spielzeit
Zuerst gespielt
Zuletzt gespielt
Liste
Diagramm
Heute
Tage|Wochen|Monate|Jahre
Diese Woche|Dieser Monat|Dieses Jahr
Gewählter Tag:|Gewählte Woche:|Gewählter Monat:|Gewähltes Jahr:
Bis zu diesem Tag:|Bis zu dieser Woche:|Bis zu diesem Monat:|Bis zu diesem Jahr:
Keine Software genutzt
Wähle eine Software aus.
Gesamt: %s
%d Titel|%d Titel
%s|bis %s
Mo|Di|Mi|Do|Fr|Sa|So
Januar|Februar|März|April|Mai|Juni|Juli|August|September|Oktober|November|Dezember
J|F|M|A|M|J|J|A|S|O|N|D
j.m.a
%d|ma
Min.|Std.
Nr. %d
Anzahl der Starts|Gesamtspielzeit|Durchschnittliche Spielzeit|Zuerst gespielt|Zuletzt gespielt
Aktivitäten: %s|Meine Aktivitäten
Log wird gelesen…
Ja|Nein|Später|Zurückholen|Entfernen|Abbrechen|Schließen|Weiter
Eine Software wurde hinzugefügt|%d Titel wurden hinzugefügt
Auf die SD-Karte konnte nicht geschrieben werden.\\nDiese Änderung wird nicht gespeichert.
Diese Software aus dem Album entfernen?\\nDie Spielzeit wird weiter gezählt.\\nSie kehrt zurück, wenn du sie wieder spielst.
Auf die SD-Karte konnte nicht geschrieben werden.\\nNichts ist verloren: Die Frage kommt beim nächsten Start wieder.
Nicht mehr fragen?\\nDas Log läuft ohne diese Einträge weiter. Ihre Kopie bleibt in einer eigenen Datei auf der Karte.
Das Datum der Konsole ist falsch.\\nDie Statistiken können nicht stimmen. Stelle das Datum in den Systemeinstellungen ein.
Einträge mit unmöglichem Datum: %d.\\nDie Uhr ging falsch. Datum ignorieren? Ihre Spielzeit bleibt in den Summen, aber nicht in den Statistiken.
Die SD-Karte ist nicht lesbar.\\nStarte die Anwendung erneut über TWiLight Menu++.
Die Zeitmessung ist nicht installiert: Spielzeit wird nicht erfasst.\\nKopiere den Ordner _nds des Logs erneut auf die SD-Karte (auch nach jedem Update von TWiLight Menu++).
Die SD-Karte ist voll oder gesperrt.\\nNicht gespeicherte Einträge: %d.\\nSchaffe Platz auf der Karte und starte dann ein Spiel.
Das Log ist beschädigt oder gelöscht.\\nFehlende Einträge: %d.\\nDie Sicherungskopie enthält sie noch. Zurückholen?
Die SD-Karte ist voll oder gesperrt.\\nDeine letzten Einträge sind zwischengespeichert, der Platz ist aber knapp. Schaffe Platz und starte dann ein Spiel.
Das Log ist sehr groß: Einige der letzten Einträge konnten nicht gelesen werden.\\nAuf der Karte ist nichts verloren.
Keine Einträge vorhanden.\\nStarte ein Spiel über TWiLight Menu++: Die Spielzeit erscheint dann hier.
Sprache|Automatisch"""
T['it'] = """Registro attività
Numero di utilizzi
Tempo di gioco
Statistiche
I miei software
START: torna al menu
Indietro
Classifica
Ordina
Tempo totale
Tempo medio
Primo utilizzo
Ultimo utilizzo
Elenco
Grafico
Oggi
Giorni|Settimane|Mesi|Anni
Questa settimana|Questo mese|Quest'anno
Giorno scelto:|Settimana scelta:|Mese scelto:|Anno scelto:
Fino a questo giorno:|Fino a questa settimana:|Fino a questo mese:|Fino a quest'anno:
Nessun software utilizzato
Scegli un software.
Totale %s
%d software|%d software
dal %s|al %s
lun|mar|mer|gio|ven|sab|dom
Gennaio|Febbraio|Marzo|Aprile|Maggio|Giugno|Luglio|Agosto|Settembre|Ottobre|Novembre|Dicembre
G|F|M|A|M|G|L|A|S|O|N|D
j/m/a
%d|ma
min|h
N. %d
Numero di utilizzi|Tempo di gioco totale|Tempo di gioco medio|Primo utilizzo|Ultimo utilizzo
Attività di %s|Le mie attività
Lettura del registro…
Sì|No|Più tardi|Ripristina|Rimuovi|Annulla|Chiudi|Avanti
È stato aggiunto un software|Sono stati aggiunti %d software
Impossibile scrivere sulla scheda SD.\\nLa modifica non sarà conservata.
Rimuovere questo software dalla raccolta?\\nIl tempo di gioco resta conteggiato.\\nTornerà se ci giochi di nuovo.
Impossibile scrivere sulla scheda SD.\\nNon è andato perso nulla: la domanda tornerà alla prossima apertura.
Non chiedere più?\\nIl registro continua senza queste sessioni. La loro copia resta sulla scheda, in un file a parte.
La data della console è sbagliata.\\nLe Statistiche non possono essere esatte. Imposta la data nelle impostazioni della console.
Sessioni con data impossibile: %d.\\nL'orologio era sbagliato. Ignorare la data? Il loro tempo resta nei totali, ma non nelle Statistiche.
Scheda SD illeggibile.\\nRiavvia l'applicazione da TWiLight Menu++.
Il cronometro non è installato: il tempo di gioco non viene registrato.\\nCopia di nuovo la cartella _nds del registro sulla scheda SD (anche dopo ogni aggiornamento di TWiLight Menu++).
La scheda SD è piena o bloccata.\\nSessioni non salvate: %d.\\nLibera spazio sulla scheda, poi avvia un gioco.
Il registro è danneggiato o cancellato.\\nSessioni mancanti: %d.\\nLa copia di riserva le ha conservate. Ripristinarle?
La scheda SD è piena o bloccata.\\nLe ultime sessioni sono conservate a parte, ma lo spazio è limitato. Libera spazio, poi avvia un gioco.
Il registro è molto grande: alcune delle ultime sessioni non sono state lette.\\nSulla scheda non è andato perso nulla.
Nessuna sessione registrata.\\nAvvia un gioco da TWiLight Menu++: il tempo di gioco apparirà qui.
Lingua|Automatica"""
T['es'] = """Registro de actividad
Veces usado
Tiempo de juego
Estadísticas
Mis programas
START: volver al menú
Volver
Clasificación
Ordenar
Tiempo total
Tiempo medio
Primer uso
Último uso
Lista
Gráfico
Hoy
Días|Semanas|Meses|Años
Esta semana|Este mes|Este año
Día seleccionado:|Semana seleccionada:|Mes seleccionado:|Año seleccionado:
Hasta este día:|Hasta esta semana:|Hasta este mes:|Hasta este año:
Ningún programa usado
Elige un programa.
Total: %s
%d programa|%d programas
del %s|al %s
lun|mar|mié|jue|vie|sáb|dom
Enero|Febrero|Marzo|Abril|Mayo|Junio|Julio|Agosto|Septiembre|Octubre|Noviembre|Diciembre
E|F|M|A|M|J|J|A|S|O|N|D
j/m/a
%d|ma
min|h
N.º %d
Número de usos|Tiempo de juego total|Tiempo de juego medio|Primer uso|Último uso
Actividad de %s|Mi actividad
Leyendo el registro…
Sí|No|Más tarde|Recuperar|Quitar|Cancelar|Cerrar|Siguiente
Se ha añadido un programa|Se han añadido %d programas
No se ha podido escribir en la tarjeta SD.\\nEste cambio no se guardará.
¿Quitar este programa de la colección?\\nSu tiempo de juego se seguirá contando.\\nVolverá si juegas otra vez.
No se ha podido escribir en la tarjeta SD.\\nNo se ha perdido nada: se volverá a preguntar la próxima vez.
¿No volver a preguntar?\\nEl registro seguirá sin estas partidas. Su copia queda en la tarjeta, en un archivo aparte.
La fecha de la consola es incorrecta.\\nLas Estadísticas no pueden ser exactas. Ajusta la fecha en la configuración de la consola.
Partidas con una fecha imposible: %d.\\nEl reloj estaba mal. ¿Ignorar su fecha? Su tiempo sigue en los totales, pero no en las Estadísticas.
No se puede leer la tarjeta SD.\\nAbre de nuevo la aplicación desde TWiLight Menu++.
El cronómetro no está instalado: el tiempo de juego no se registra.\\nCopia de nuevo la carpeta _nds del registro en la tarjeta SD (también tras cada actualización de TWiLight Menu++).
La tarjeta SD está llena o bloqueada.\\nPartidas que no se han guardado: %d.\\nLibera espacio en la tarjeta y abre un juego.
El registro está dañado o borrado.\\nPartidas que faltan: %d.\\nLa copia de seguridad las conserva. ¿Recuperarlas?
La tarjeta SD está llena o bloqueada.\\nTus últimas partidas se guardan aparte, pero queda poco espacio. Libera espacio y abre un juego.
El registro es muy grande: algunas de las últimas partidas no se han podido leer.\\nNo se ha perdido nada en la tarjeta.
No hay partidas registradas.\\nAbre un juego desde TWiLight Menu++: su tiempo de juego aparecerá aquí.
Idioma|Automático"""
T['ja'] = """思い出きろく帳
遊んだ回数
プレイ時間
毎日のきろく
ソフト図鑑
START:メニューにもどる
もどる
ランキング
ならべかえ
遊んだ時間
1回に遊んだ時間
初めて遊んだ日
最後に遊んだ日
リスト
グラフ
今日
1日|1週間|1か月|1年
今週|今月|今年
この日:|この週:|この月:|この年:
この日まで:|この週まで:|この月まで:|この年まで:
遊んだソフトはありません
ソフトを選んでください。
合計%s回
%d本|%d本
%s|~ %s
月|火|水|木|金|土|日
1月|2月|3月|4月|5月|6月|7月|8月|9月|10月|11月|12月
1|2|3|4|5|6|7|8|9|10|11|12
a/m/j
%d年|am
分|時間
%d位
遊んだ回数|遊んだ時間|1回に遊んだ時間|初めて遊んだ日|最後に遊んだ日
%sのきろく|わたしのきろく
きろくを読みこんでいます…
はい|いいえ|あとで|もどす|消す|やめる|とじる|次へ
ソフトが1本追加されました|ソフトが%d本追加されました
SDカードに書きこめませんでした。\\nこの変更は保存されません。
このソフトを図鑑から消しますか?\\nプレイ時間は記録に残ります。\\nもう一度遊ぶと、また表示されます。
SDカードに書きこめませんでした。\\n何も失われていません。次に開いたとき、もう一度確認します。
もう確認しませんか?\\nこの記録なしで続けます。コピーは別のファイルとしてカードに残ります。
本体の日付が正しくありません。\\n統計は正しく表示できません。本体設定で日付を設定してください。
ありえない日付の記録: %d\\n時計がずれていました。日付を無視しますか? 時間は合計に残りますが、統計には出ません。
SDカードを読みこめません。\\nTWiLight Menu++からもう一度起動してください。
時間をはかるプログラムがありません。プレイ時間は記録されていません。\\n_ndsフォルダーをSDカードにもう一度コピーしてください(TWiLight Menu++の更新後も必要です)。
SDカードがいっぱいか、書きこみ禁止です。\\n保存できなかった記録: %d件\\nカードの空きをふやしてから、ゲームを起動してください。
記録がこわれているか、消されています。\\n足りない記録: %d件\\nバックアップに残っています。もどしますか?
SDカードがいっぱいか、書きこみ禁止です。\\n最近の記録は別に保存していますが、場所は多くありません。空きをふやしてから、ゲームを起動してください。
記録がとても大きいため、最近の記録の一部を読みこめませんでした。\\nカードの記録は失われていません。
まだ記録がありません。\\nTWiLight Menu++からゲームを起動すると、ここにプレイ時間が表示されます。
言語|自動"""
T['zh'] = """活动记录
使用次数
游戏时间
每日记录
软件图鉴
START:返回菜单
返回
排行榜
排序
总游戏时间
平均游戏时间
首次使用
最近使用
列表
图表
今天
日|周|月|年
本周|本月|今年
所选日期:|所选周:|所选月份:|所选年份:
截至当天:|截至当周:|截至当月:|截至当年:
没有使用过软件
请选择软件。
共%s次
%d款软件|%d款软件
%s|至 %s
一|二|三|四|五|六|日
1月|2月|3月|4月|5月|6月|7月|8月|9月|10月|11月|12月
1|2|3|4|5|6|7|8|9|10|11|12
a/m/j
%d年|am
分|小时
第%d名
使用次数|总游戏时间|平均游戏时间|首次使用|最近使用
%s的记录|我的记录
正在读取记录…
是|否|以后|恢复|移除|取消|关闭|下一页
添加了1款软件|添加了%d款软件
无法写入SD卡。\\n此更改不会保存。
要从图鉴中移除此软件吗?\\n游戏时间仍会保留。\\n再次游玩后会重新出现。
无法写入SD卡。\\n没有丢失任何内容,下次打开时会再次询问。
不再询问吗?\\n记录将不包含这些内容。副本会作为单独的文件保留在卡中。
主机的日期不正确。\\n统计无法准确显示。请在主机设置中设定日期。
日期不可能的记录: %d\\n当时时钟不准。忽略这些日期吗? 时间仍计入总计, 但不再显示在统计中。
无法读取SD卡。\\n请从TWiLight Menu++重新启动本程序。
未安装计时程序,游戏时间没有被记录。\\n请将记录的_nds文件夹重新复制到SD卡(每次更新TWiLight Menu++后也需要)。
SD卡已满或被锁定。\\n未能保存的记录:%d\\n请清理卡的空间,然后启动游戏。
记录已损坏或被删除。\\n缺少的记录:%d\\n备份中仍有保留。要恢复吗?
SD卡已满或被锁定。\\n最近的记录已另行保存,但空间有限。请清理空间,然后启动游戏。
记录非常大,部分最近的记录无法读取。\\n卡中的内容没有丢失。
还没有记录。\\n从TWiLight Menu++启动游戏后,游戏时间会显示在这里。
语言|自动"""
T['ko'] = """활동 기록
사용 횟수
플레이 시간
매일의 기록
소프트웨어 도감
START: 메뉴로 돌아가기
뒤로
랭킹
정렬
총 플레이 시간
평균 플레이 시간
처음 사용한 날
마지막 사용한 날
목록
그래프
오늘
일|주|월|년
이번 주|이번 달|올해
선택한 날:|선택한 주:|선택한 달:|선택한 해:
이날까지:|이 주까지:|이 달까지:|이 해까지:
사용한 소프트웨어 없음
소프트웨어를 선택하세요.
총 %s회
소프트웨어 %d개|소프트웨어 %d개
%s|~ %s
월|화|수|목|금|토|일
1월|2월|3월|4월|5월|6월|7월|8월|9월|10월|11월|12월
1|2|3|4|5|6|7|8|9|10|11|12
a/m/j
%d년|am
분|시간
%d위
사용 횟수|총 플레이 시간|평균 플레이 시간|처음 사용한 날|마지막 사용한 날
%s의 기록|나의 기록
기록을 읽는 중…
예|아니요|나중에|복원|제거|취소|닫기|다음
소프트웨어 1개가 추가되었습니다|소프트웨어 %d개가 추가되었습니다
SD 카드에 쓸 수 없습니다.\\n이 변경 사항은 저장되지 않습니다.
이 소프트웨어를 도감에서 제거할까요?\\n플레이 시간은 계속 기록에 남습니다.\\n다시 플레이하면 돌아옵니다.
SD 카드에 쓸 수 없습니다.\\n잃어버린 것은 없습니다. 다음에 열 때 다시 묻습니다.
더 이상 묻지 않을까요?\\n이 기록 없이 계속합니다. 사본은 카드에 별도 파일로 남습니다.
본체 날짜가 잘못되었습니다.\\n통계가 정확할 수 없습니다. 본체 설정에서 날짜를 맞추세요.
날짜가 불가능한 기록: %d\\n시계가 잘못되어 있었습니다. 날짜를 무시할까요? 시간은 합계에 남지만 통계에는 나오지 않습니다.
SD 카드를 읽을 수 없습니다.\\nTWiLight Menu++에서 다시 실행하세요.
시간 측정 프로그램이 설치되지 않아 플레이 시간이 기록되지 않습니다.\\n_nds 폴더를 SD 카드에 다시 복사하세요(TWiLight Menu++ 업데이트 후에도 필요).
SD 카드가 가득 찼거나 잠겨 있습니다.\\n저장하지 못한 기록: %d개\\n카드 공간을 확보한 뒤 게임을 실행하세요.
기록이 손상되었거나 지워졌습니다.\\n없어진 기록: %d개\\n백업에 남아 있습니다. 복원할까요?
SD 카드가 가득 찼거나 잠겨 있습니다.\\n최근 기록은 따로 보관되지만 공간이 적습니다. 공간을 확보한 뒤 게임을 실행하세요.
기록이 매우 커서 최근 기록 일부를 읽지 못했습니다.\\n카드의 기록은 사라지지 않았습니다.
아직 기록이 없습니다.\\nTWiLight Menu++에서 게임을 실행하면 플레이 시간이 여기에 표시됩니다.
언어|자동"""
T['pl'] = """Dziennik aktywności
Liczba uruchomień
Czas gry
Statystyki
Moje programy
START: powrót do menu
Wróć
Ranking
Sortuj
Łączny czas gry
Średni czas gry
Pierwsze użycie
Ostatnie użycie
Lista
Wykres
Dzisiaj
Dni|Tygodnie|Miesiące|Lata
Ten tydzień|Ten miesiąc|Ten rok
Wybrany dzień:|Wybrany tydzień:|Wybrany miesiąc:|Wybrany rok:
Do tego dnia:|Do tego tygodnia:|Do tego miesiąca:|Do tego roku:
Brak użytych programów
Wybierz program.
Razem: %s
Programy: %d|Programy: %d
od %s|do %s
pon|wt|śr|czw|pt|sob|nie
Styczeń|Luty|Marzec|Kwiecień|Maj|Czerwiec|Lipiec|Sierpień|Wrzesień|Październik|Listopad|Grudzień
S|L|M|K|M|C|L|S|W|P|L|G
j.m.a
%d|ma
min|h
Nr %d
Liczba uruchomień|Łączny czas gry|Średni czas gry|Pierwsze użycie|Ostatnie użycie
Aktywność: %s|Moja aktywność
Odczytywanie dziennika…
Tak|Nie|Później|Przywróć|Usuń|Anuluj|Zamknij|Dalej
Dodano nowy program|Dodane programy: %d
Nie udało się zapisać na karcie SD.\\nTa zmiana nie zostanie zachowana.
Usunąć ten program z kolekcji?\\nJego czas gry nadal będzie liczony.\\nWróci, jeśli znów go uruchomisz.
Nie udało się zapisać na karcie SD.\\nNic nie przepadło: pytanie wróci przy następnym otwarciu.
Nie pytać więcej?\\nDziennik będzie działał bez tych sesji. Ich kopia zostanie na karcie w osobnym pliku.
Data konsoli jest błędna.\\nStatystyki nie mogą być dokładne. Ustaw datę w ustawieniach konsoli.
Sesje z niemożliwą datą: %d.\\nZegar był źle ustawiony. Zignorować datę? Ich czas zostaje w sumach, ale nie w statystykach.
Nie można odczytać karty SD.\\nUruchom aplikację ponownie z TWiLight Menu++.
Stoper nie jest zainstalowany: czas gry nie jest zapisywany.\\nSkopiuj ponownie folder _nds dziennika na kartę SD (także po każdej aktualizacji TWiLight Menu++).
Karta SD jest pełna lub zablokowana.\\nNiezapisane sesje: %d.\\nZwolnij miejsce na karcie, a potem uruchom grę.
Dziennik jest uszkodzony lub usunięty.\\nBrakujące sesje: %d.\\nKopia zapasowa je zachowała. Przywrócić?
Karta SD jest pełna lub zablokowana.\\nOstatnie sesje są przechowywane osobno, ale miejsca jest mało. Zwolnij miejsce, a potem uruchom grę.
Dziennik jest bardzo duży: części ostatnich sesji nie udało się odczytać.\\nNa karcie nic nie przepadło.
Brak zapisanych sesji.\\nUruchom grę z TWiLight Menu++, a jej czas pojawi się tutaj.
Język|Automatycznie"""
T['pt'] = """Registo de atividade
N.º de utilizações
Tempo de jogo
Estatísticas
Os meus títulos
START: voltar ao menu
Voltar
Classificação
Ordenar
Tempo total
Tempo médio
Primeira utilização
Última utilização
Lista
Gráfico
Hoje
Dias|Semanas|Meses|Anos
Esta semana|Este mês|Este ano
Dia selecionado:|Semana selecionada:|Mês selecionado:|Ano selecionado:
Até este dia:|Até esta semana:|Até este mês:|Até este ano:
Nenhum título utilizado
Escolha um título.
Total: %s
%d título|%d títulos
de %s|a %s
seg|ter|qua|qui|sex|sáb|dom
Janeiro|Fevereiro|Março|Abril|Maio|Junho|Julho|Agosto|Setembro|Outubro|Novembro|Dezembro
J|F|M|A|M|J|J|A|S|O|N|D
j/m/a
%d|ma
min|h
N.º %d
Número de utilizações|Tempo de jogo total|Tempo de jogo médio|Primeira utilização|Última utilização
Atividade de %s|A minha atividade
A ler o registo…
Sim|Não|Mais tarde|Restaurar|Remover|Cancelar|Fechar|Seguinte
Foi adicionado um título|Foram adicionados %d títulos
Não foi possível escrever no cartão SD.\\nEsta alteração não será guardada.
Remover este título da coleção?\\nO tempo de jogo continua a contar.\\nVoltará se jogar novamente.
Não foi possível escrever no cartão SD.\\nNada se perdeu: a pergunta voltará na próxima abertura.
Não perguntar mais?\\nO registo continua sem estas sessões. A cópia fica no cartão, num ficheiro à parte.
A data da consola está errada.\\nAs Estatísticas não podem estar certas. Acerte a data nas definições da consola.
Sessões com uma data impossível: %d.\\nO relógio estava errado. Ignorar a data? O tempo fica nos totais, mas não nas Estatísticas.
Não é possível ler o cartão SD.\\nAbra novamente a aplicação a partir do TWiLight Menu++.
O cronómetro não está instalado: o tempo de jogo não é registado.\\nCopie novamente a pasta _nds do registo para o cartão SD (também após cada atualização do TWiLight Menu++).
O cartão SD está cheio ou bloqueado.\\nSessões que não foram guardadas: %d.\\nLiberte espaço no cartão e abra um jogo.
O registo está danificado ou foi apagado.\\nSessões em falta: %d.\\nA cópia de segurança guardou-as. Restaurar?
O cartão SD está cheio ou bloqueado.\\nAs últimas sessões estão guardadas à parte, mas há pouco espaço. Liberte espaço e abra um jogo.
O registo é muito grande: algumas das últimas sessões não puderam ser lidas.\\nNada se perdeu no cartão.
Nenhuma sessão registada.\\nAbra um jogo no TWiLight Menu++: o tempo de jogo aparecerá aqui.
Idioma|Automático"""
T['ru'] = """Журнал активности
Число запусков
Время игры
Статистика
Мои программы
START: вернуться в меню
Назад
Рейтинг
Порядок
Общее время игры
Среднее время игры
Первый запуск
Последний запуск
Список
График
Сегодня
Дни|Недели|Месяцы|Годы
Эта неделя|Этот месяц|Этот год
Выбранный день:|Выбранная неделя:|Выбранный месяц:|Выбранный год:
По этот день:|По эту неделю:|По этот месяц:|По этот год:
Программы не запускались
Выберите программу.
Всего: %s
Программы: %d|Программы: %d
с %s|по %s
пн|вт|ср|чт|пт|сб|вс
Январь|Февраль|Март|Апрель|Май|Июнь|Июль|Август|Сентябрь|Октябрь|Ноябрь|Декабрь
Я|Ф|М|А|М|И|И|А|С|О|Н|Д
j.m.a
%d|ma
мин|ч
№ %d
Число запусков|Общее время игры|Среднее время игры|Первый запуск|Последний запуск
Журнал: %s|Мой журнал
Чтение журнала…
Да|Нет|Позже|Вернуть|Убрать|Отмена|Закрыть|Далее
Добавлена новая программа|Добавлено программ: %d
Не удалось записать на карту SD.\\nЭто изменение не сохранится.
Убрать программу из коллекции?\\nВремя игры по-прежнему учитывается.\\nОна вернётся, если запустить её снова.
Не удалось записать на карту SD.\\nНичего не потеряно: вопрос появится при следующем запуске.
Больше не спрашивать?\\nЖурнал продолжится без этих записей. Их копия останется на карте в отдельном файле.
Дата консоли неверна.\\nСтатистика не может быть точной. Установите дату в настройках консоли.
Сеансы с невозможной датой: %d.\\nЧасы были сбиты. Не учитывать дату? Время останется в итогах, но не в статистике.
Карта SD не читается.\\nЗапустите приложение снова из TWiLight Menu++.
Счётчик времени не установлен: время игры не записывается.\\nСнова скопируйте папку _nds журнала на карту SD (и после каждого обновления TWiLight Menu++).
Карта SD заполнена или заблокирована.\\nНе удалось сохранить записи: %d.\\nОсвободите место и запустите игру.
Журнал повреждён или удалён.\\nНе хватает записей: %d.\\nОни есть в резервной копии. Вернуть их?
Карта SD заполнена или заблокирована.\\nПоследние записи хранятся отдельно, но места мало. Освободите место и запустите игру.
Журнал очень большой: часть последних записей не удалось прочитать.\\nНа карте ничего не потеряно.
Записей пока нет.\\nЗапустите игру из TWiLight Menu++, и время игры появится здесь.
Язык|Автоматически"""
T['sv'] = """Aktivitetslogg
Antal starter
Speltid
Statistik
Mina program
START: tillbaka till menyn
Tillbaka
Topplista
Sortera
Total speltid
Genomsnittlig tid
Första gången
Senaste gången
Lista
Diagram
Idag
Dagar|Veckor|Månader|År
Denna vecka|Denna månad|I år
Vald dag:|Vald vecka:|Vald månad:|Valt år:
Till och med dagen:|Till och med veckan:|Till och med månaden:|Till och med året:
Inga program har använts
Välj ett program.
Totalt %s
%d program|%d program
%s|till %s
mån|tis|ons|tor|fre|lör|sön
Januari|Februari|Mars|April|Maj|Juni|Juli|Augusti|September|Oktober|November|December
J|F|M|A|M|J|J|A|S|O|N|D
a-m-j
%d|ma
min|tim
Nr %d
Antal starter|Total speltid|Genomsnittlig speltid|Första gången|Senaste gången
Aktivitet: %s|Min aktivitet
Läser loggen…
Ja|Nej|Senare|Återställ|Ta bort|Avbryt|Stäng|Nästa
Ett program har lagts till|%d program har lagts till
Det gick inte att skriva till SD-kortet.\\nÄndringen sparas inte.
Ta bort programmet från samlingen?\\nSpeltiden räknas fortfarande.\\nDet kommer tillbaka om du spelar igen.
Det gick inte att skriva till SD-kortet.\\nInget är förlorat: frågan kommer tillbaka nästa gång.
Sluta fråga?\\nLoggen fortsätter utan dessa speltillfällen. Kopian finns kvar på kortet i en egen fil.
Konsolens datum är fel.\\nStatistiken kan inte stämma. Ställ in datumet i konsolens inställningar.
Spelpass med omöjligt datum: %d.\\nKlockan gick fel. Ignorera datumet? Tiden finns kvar i totalerna, men inte i statistiken.
SD-kortet kan inte läsas.\\nStarta programmet igen från TWiLight Menu++.
Tidtagningen är inte installerad: speltiden registreras inte.\\nKopiera loggens _nds-mapp till SD-kortet igen (även efter varje uppdatering av TWiLight Menu++).
SD-kortet är fullt eller låst.\\nSpeltillfällen som inte kunde sparas: %d.\\nFrigör utrymme och starta sedan ett spel.
Loggen är skadad eller raderad.\\nSpeltillfällen som saknas: %d.\\nSäkerhetskopian har dem kvar. Återställa dem?
SD-kortet är fullt eller låst.\\nDe senaste speltillfällena sparas separat, men utrymmet är begränsat. Frigör utrymme och starta sedan ett spel.
Loggen är mycket stor: några av de senaste speltillfällena kunde inte läsas.\\nInget är förlorat på kortet.
Inga speltillfällen registrerade.\\nStarta ett spel från TWiLight Menu++ så visas speltiden här.
Språk|Automatiskt"""
T['tr'] = """Etkinlik Günlüğü
Kullanım sayısı
Oyun süresi
İstatistikler
Yazılımlarım
START: Menüye dön
Geri
Sıralama
Sırala
Toplam oyun süresi
Ortalama süre
İlk kullanım
Son kullanım
Liste
Grafik
Bugün
Günler|Haftalar|Aylar|Yıllar
Bu hafta|Bu ay|Bu yıl
Seçilen gün:|Seçilen hafta:|Seçilen ay:|Seçilen yıl:
Bu güne kadar:|Bu haftaya kadar:|Bu aya kadar:|Bu yıla kadar:
Hiç yazılım kullanılmadı
Bir yazılım seçin.
Toplam %s
%d yazılım|%d yazılım
%s|– %s
Pzt|Sal|Çar|Per|Cum|Cmt|Paz
Ocak|Şubat|Mart|Nisan|Mayıs|Haziran|Temmuz|Ağustos|Eylül|Ekim|Kasım|Aralık
O|Ş|M|N|M|H|T|A|E|E|K|A
j.m.a
%d|ma
dk|sa
No. %d
Kullanım sayısı|Toplam oyun süresi|Ortalama oyun süresi|İlk kullanım|Son kullanım
Etkinlik: %s|Etkinliklerim
Günlük okunuyor…
Evet|Hayır|Sonra|Geri yükle|Kaldır|İptal|Kapat|İleri
Bir yazılım eklendi|%d yazılım eklendi
SD karta yazılamadı.\\nBu değişiklik saklanmayacak.
Bu yazılım koleksiyondan kaldırılsın mı?\\nOyun süresi sayılmaya devam eder.\\nTekrar oynarsanız geri gelir.
SD karta yazılamadı.\\nHiçbir şey kaybolmadı: Bir sonraki açılışta yeniden sorulacak.
Bir daha sorulmasın mı?\\nGünlük bu kayıtlar olmadan devam eder. Kopyaları kartta ayrı bir dosyada kalır.
Konsolun tarihi yanlış.\\nİstatistikler doğru olamaz. Tarihi konsol ayarlarından düzeltin.
İmkânsız tarihli oturumlar: %d.\\nSaat yanlıştı. Tarihleri yok sayılsın mı? Süreleri toplamlarda kalır, ama istatistiklerde görünmez.
SD kart okunamıyor.\\nUygulamayı TWiLight Menu++ üzerinden yeniden başlatın.
Süre ölçer kurulu değil: Oyun süresi kaydedilmiyor.\\nGünlüğün _nds klasörünü SD karta yeniden kopyalayın (her TWiLight Menu++ güncellemesinden sonra da gerekir).
SD kart dolu veya kilitli.\\nKaydedilemeyen kayıtlar: %d.\\nKartta yer açın, sonra bir oyun başlatın.
Günlük bozulmuş veya silinmiş.\\nEksik kayıtlar: %d.\\nYedekte duruyorlar. Geri yüklensin mi?
SD kart dolu veya kilitli.\\nSon kayıtlar ayrı bir yerde tutuluyor, ancak yer az. Yer açın, sonra bir oyun başlatın.
Günlük çok büyük: Son kayıtların bir kısmı okunamadı.\\nKartta hiçbir şey kaybolmadı.
Henüz kayıt yok.\\nTWiLight Menu++ üzerinden bir oyun başlatın: Oyun süresi burada görünecek.
Dil|Otomatik"""
T['nl'] = """Activiteitenlog
Aantal keer gebruikt
Speeltijd
Statistieken
Mijn software
START: terug naar menu
Terug
Ranglijst
Sorteren
Totale speeltijd
Gem. speeltijd
Eerst gebruikt
Laatst gebruikt
Lijst
Grafiek
Vandaag
Dagen|Weken|Maanden|Jaren
Deze week|Deze maand|Dit jaar
Gekozen dag:|Gekozen week:|Gekozen maand:|Gekozen jaar:
Tot en met deze dag:|Tot en met deze week:|Tot en met deze maand:|Tot en met dit jaar:
Geen software gebruikt
Kies een titel.
Totaal %s
%d titel|%d titels
%s|t/m %s
ma|di|wo|do|vr|za|zo
Januari|Februari|Maart|April|Mei|Juni|Juli|Augustus|September|Oktober|November|December
J|F|M|A|M|J|J|A|S|O|N|D
j-m-a
%d|ma
min|u
Nr. %d
Aantal keer gebruikt|Totale speeltijd|Gemiddelde speeltijd|Eerst gebruikt|Laatst gebruikt
Activiteit van %s|Mijn activiteit
Logboek lezen…
Ja|Nee|Later|Herstellen|Verwijderen|Annuleren|Sluiten|Volgende
Er is een titel toegevoegd|Er zijn %d titels toegevoegd
Er kon niet naar de SD-kaart worden geschreven.\\nDeze wijziging wordt niet bewaard.
Deze titel uit de collectie verwijderen?\\nDe speeltijd blijft meetellen.\\nHij komt terug als je hem weer speelt.
Er kon niet naar de SD-kaart worden geschreven.\\nEr is niets verloren: de vraag komt de volgende keer terug.
Niet meer vragen?\\nHet logboek gaat verder zonder deze sessies. De kopie blijft in een apart bestand op de kaart.
De datum van de console is onjuist.\\nDe statistieken kunnen niet kloppen. Stel de datum in via de systeeminstellingen.
Sessies met een onmogelijke datum: %d.\\nDe klok stond verkeerd. Datum negeren? Hun speeltijd blijft in de totalen, maar niet in de statistieken.
De SD-kaart kan niet worden gelezen.\\nStart de toepassing opnieuw vanuit TWiLight Menu++.
De tijdmeting is niet geïnstalleerd: speeltijd wordt niet bijgehouden.\\nKopieer de map _nds van het logboek opnieuw naar de SD-kaart (ook na elke update van TWiLight Menu++).
De SD-kaart is vol of vergrendeld.\\nSessies die niet bewaard konden worden: %d.\\nMaak ruimte vrij en start daarna een spel.
Het logboek is beschadigd of gewist.\\nOntbrekende sessies: %d.\\nDe reservekopie heeft ze nog. Terugzetten?
De SD-kaart is vol of vergrendeld.\\nJe laatste sessies worden apart bewaard, maar er is weinig ruimte. Maak ruimte vrij en start daarna een spel.
Het logboek is erg groot: een deel van de laatste sessies kon niet worden gelezen.\\nOp de kaart is niets verloren.
Geen sessies opgeslagen.\\nStart een spel vanuit TWiLight Menu++: de speeltijd verschijnt hier.
Taal|Automatisch"""
T = {c: dict(zip(CLES, t.split('\n'))) if len(t.split('\n')) == len(CLES) else sys.exit('%s : %d lignes au lieu de %d' % (c, len(t.split('\n')), len(CLES))) for c, t in T.items()}
ref = lambda v: sorted(re.findall(r'%[ds]', v))
for c, n, *_ in LANGUES:
    for k in CLES:
        v = T[c][k]; p = v.split('|'); q = T['fr'][k].split('|')
        assert len(p) == PARTS.get(k, 1) and all(p), (c, k, 'morceaux', len(p))
        for a, b in zip(p, q): assert ref(a) == ref(b) or k == 'AJOUTS', (c, k, a, b)
# bouton de la vue par mois : « Ce mois » est le texte exact de la 3DS française ; ailleurs, le texte de la molette
CLES.insert(CLES.index('AUJ') + 1, 'CEMOIS')
for c in T: T[c]['CEMOIS'] = 'Ce mois' if c == 'fr' else T[c]['CETTE'].split('|')[1]
def large(c): return ord(c) >= 0x2E80 and not 0xAC00 <= ord(c) <= 0xD7A3
for c in ('ja', 'zh'):   # ponctuation pleine largeur entre les caractères d'Asie
    for k in CLES:
        if k in ('DATE', 'ANNEE'): continue
        v = T[c][k]
        for a, b in ((',', '，'), (':', '：'), ('?', '？'), ('!', '！')): v = re.sub(r'(?<=[^\x00-\x7f])%s ?|(?<=START)%s ?' % (re.escape(a), re.escape(a)), b, v)
        T[c][k] = v
# Chinois et japonais partagent des codes, mais pas les mêmes dessins : les caractères chinois ont leur propre place (U+E000…)
ZH = {c: 0xE000 + i for i, c in enumerate(sorted({c for v in list(T['zh'].values()) + ['简体中文'] for c in v if 0x4E00 <= ord(c) <= 0x9FFF}))}
def zh(v): return ''.join(chr(ZH.get(c, ord(c))) for c in v)
T['zh'] = {k: zh(v) for k, v in T['zh'].items()}; LANGUES = [(c, zh(n) if c == 'zh' else n, a, b) for c, n, a, b in LANGUES]
# tailles où un texte est dessiné : inutile de garder tous les caractères d'Asie partout
TAILLES = {11: 'F_TOTAL UTILS F_MOYEN F_PREMIERE F_DERNIERE', 13: 'LANGUE QUITTER RETOUR CLASSEMENT ORDRE LISTE GRAPHIQUE AUJ CEMOIS PERIODES JOURS CRITERES LECTURE SEMAINE MOIS ANNEE UNITES',
    15: 'MOIS ANNEE STATS LOGI TITRE SEMAINE', 16: 'TITRE', 19: 'STATS LOGI', 9: 'UNITES'}
def pour(z):
    t = {c for l in T.values() for k in (TAILLES[z].split() if z in TAILLES else CLES) for c in l[k]}
    if z in (10, 12): t |= {c for l in LANGUES for c in l[1]}
    return {ord(c) for c in t if ord(c) >= 32 and c != '\\'}
def caracteres():
    """caractères utilisés par langue"""
    return {c: set(''.join(T[c].values()).replace('\\n', '') + n) for c, n, *_ in LANGUES}
def ecrire(dossier):
    h = '// Créé par outils/langues.py : ne pas modifier à la main.\n#pragma once\nenum Texte { ' + ', '.join('T_' + k for k in CLES) + ', NTEXTES };\nenum { NLANGUES = %d };\n' % len(LANGUES)
    h += 'struct Langue { char code[3]; signed char console, twilight; const char* nom; const char* t[NTEXTES]; };\nextern const Langue LANGUES[NLANGUES];\n'
    s = '// Créé par outils/langues.py : ne pas modifier à la main.\n#include "textes.h"\nconst Langue LANGUES[NLANGUES] = {\n'
    for c, n, a, b in LANGUES: s += '{ "%s", %d, %d, "%s", {\n' % (c, a, b, n) + ''.join('\t"%s",\n' % T[c][k].replace('|', '\\0') for k in CLES) + '} },\n'
    # « \0 » suivi d'un chiffre serait lu comme un seul nombre : on coupe la chaîne
    s = re.sub(r'\\0(?=[0-9])', r'\\0" "', s) + '};\n'
    pathlib.Path(dossier, 'textes.h').write_bytes(h.encode()); pathlib.Path(dossier, 'textes.cpp').write_bytes(s.encode())
if __name__ == '__main__':
    ecrire(pathlib.Path(__file__).resolve().parents[1] / 'application/source'); C = caracteres(); print(len(ZH), 'caractères chinois,', len(LANGUES), 'langues,', len(CLES), 'textes,', len(set().union(*C.values())), 'caractères différents')
