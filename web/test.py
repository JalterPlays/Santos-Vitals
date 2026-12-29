"""Optional browser tests. Playwright serves the built HTML entirely in memory."""
import os
from base64 import b64decode
from pathlib import Path

from playwright.sync_api import sync_playwright


def test_web():
    html = Path(__file__).with_name('index.html').read_bytes()
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=os.getenv('CHROMIUM'))
        page = browser.new_page(viewport={'width': 990, 'height': 800})
        errors = []
        page.on('pageerror', lambda error: errors.append(str(error)))

        def serve(route):
            if route.request.url == 'https://vitals.test/':
                route.fulfill(body=html, content_type='text/html; charset=utf-8')
            else:
                errors.append('Unexpected network request ' + route.request.url)
                route.abort()

        page.route('**/*', serve)
        page.add_init_script("""
          window.mockTime = 100000
          Date.now = () => window.mockTime
          window.Notification = class {
            static async requestPermission() { return 'granted' }
            constructor(title, options) { window.lastNotice = [title, options.body] }
          }
        """)
        page.set_default_timeout(4500)
        page.goto('https://vitals.test/')
        page.evaluate('document.fonts.ready')
        find = page.locator

        def click(selector):
            find(selector).click()

        def settings_click(selector):
            click('#settings')
            click(selector)
            click('#done')

        def checked(selector):
            return find(selector).get_attribute('aria-checked') == 'true'

        def advance(ms):
            page.evaluate("""ms => {
              window.mockTime += ms
              document.dispatchEvent(new Event('visibilitychange'))
            }""", ms)

        def clocks():
            return find('.time').all_text_contents()

        def edit(i, minutes):
            field = find('input').nth(i)
            field.fill(str(minutes))
            field.press('Enter')

        assert clocks() == ['120:00', '120:00']
        assert find('.log').first.is_disabled() and find('.snooze select').last.is_disabled()
        click('#start')
        advance(90*60000)
        assert clocks() == ['30:00', '30:00']
        click('article:first-child .step > button:last-child')
        assert clocks() == ['31:00', '30:00']
        click('#start')
        find('article:first-child input').press('ArrowDown')
        assert clocks() == ['30:00', '30:00']
        find('article:last-child .snooze select').select_option('5')
        assert clocks() == ['30:00', '35:00'] and find('article:last-child input').input_value() == '120'
        click('article:first-child .log')
        assert clocks() == ['120:00','35:00'] and find('#meals').text_content() == '1'
        advance(60000)
        assert find('#elapsed').text_content() == '01:30:00'
        click('#mini')
        assert find('#hudView').is_visible() and find('.hudTime').all_text_contents()==clocks()
        click('#settings')
        click('[data-tab="display"]')
        find('#hudStyle').select_option('1')
        assert 'rings' in find('#hudView').get_attribute('class')
        click('[data-tab="keys"]')
        click('#hotkeys')
        click('#bindings button >> nth=0')
        page.keyboard.press('Control+Alt+k')
        assert 'Ctrl + Alt + K' in find('#bindings').text_content()
        click('#done')
        page.keyboard.press('Control+Alt+k')
        page.keyboard.press('Control+Alt+d')
        assert find('#meals').text_content()=='2' and find('#drinks').text_content()=='1'
        page.keyboard.press('Control+Alt+h')
        assert find('#hudView').is_hidden()
        click('#reset')
        assert find('#elapsed').text_content()=='00:00:00' and find('#meals').text_content()=='0'
        click('#settings')
        click('[data-tab="profiles"]')
        click('#new')
        find('#pName').fill('Mission Row')
        find('#pFood').fill('38')
        find('#pDrink').fill('72')
        click('#eDrink')
        click('#editor .positive')
        assert clocks()==['38:00','OFF']
        page.reload()
        assert clocks()==['38:00','OFF'] and find('#servers').input_value()=='1'
        find('#servers').select_option('0')
        assert clocks()==['120:00','120:00']
        click('#settings')
        find('#alertDuration').select_option('3')
        find('#alertCorner').select_option('0')
        find('#alertSize').select_option('125')
        find('#alertOpacity').select_option('85')
        find('#volume').fill('25')
        find('.tone select').last.select_option('2')
        with page.expect_file_chooser() as files:
            find('.tone select').last.select_option('4')
        wav = b64decode(find('#wood').get_attribute('src').split(',',1)[1])
        files.value.set_files({'name':'sample.wav','mimeType':'audio/wav','buffer':wav})
        page.wait_for_function('localStorage.getItem("tone1")==="4"')
        assert find('.tone select').last.input_value()=='5'
        with page.expect_file_chooser() as files:
            find('.tone select').last.select_option('4')
        files.value.set_files({'name':'broken.wav','mimeType':'audio/wav','buffer':b'Broken'})
        page.wait_for_function("document.querySelector('#info').textContent.startsWith('Use a playable')")
        assert find('.tone select').last.input_value()=='5'
        click('#testAlert')
        assert find('#toast').is_visible() and find('#toast').evaluate('el=>el.style.left')=='14px'
        assert find('#bell').evaluate('a=>a.volume')==.25
        click('#done')
        click('#reset')
        assert find('.item').evaluate_all('items => items.every(el => el.naturalWidth > 0)')
        assert find('#bell').evaluate('el => el.duration') == 1.8
        assert page.evaluate('document.getAnimations().length') > 0

        settings_click('#motion')
        assert not checked('#motion') and page.evaluate('document.getAnimations().length') == 0
        hunger = 'article:first-child .shortcuts '
        thirst = 'article:last-child .shortcuts '
        five, ten = 'button:first-child', 'button:nth-child(2)'
        assert find(hunger + '.save').is_disabled() and find(thirst + '.save').is_disabled()
        click(hunger + five)
        click(thirst + ten)
        assert clocks() == ['125:00', '130:00']
        click(hunger + '.save')
        assert find(hunger + '.save').is_disabled() and find(thirst + '.save').is_enabled()
        page.reload()
        assert clocks() == ['125:00', '120:00']
        find('input').nth(1).fill('45')
        click(thirst + '.save')
        click('#start')
        advance(37400)
        click(hunger + ten)
        assert clocks() == ['134:23', '44:23']
        click('#start')
        click(thirst + five)
        advance(60000)
        assert clocks() == ['134:23', '49:23']
        click('#start')
        advance(23000)
        assert clocks() == ['134:00', '49:00']
        click('#reset')
        assert clocks() == ['125:00', '45:00']
        edit(0, 994)
        assert find(hunger + five).is_enabled() and find(hunger + ten).is_disabled()
        click(hunger + five)
        assert clocks()[0] == '999:00' and find(hunger + five).is_disabled()
        edit(0, 0)
        edit(1, 1245)
        assert clocks() == ['01:00', '999:00']
        edit(1, 2)
        click('#start')
        advance(37000)
        assert clocks() == ['00:23', '01:23']
        click('#start')
        advance(1800000)
        assert clocks() == ['00:23', '01:23'] and find('#state').text_content() == 'PAUSED'
        click('#start')
        advance(19000)
        assert 'LOW' in find('article:first-child .percent').text_content()
        advance(4010)
        assert clocks() == ['01:00', '01:00'] and find('#message').text_content() == 'Time to eat!'
        assert find('#toast').is_visible()
        page.wait_for_function('document.querySelector("audio").currentTime > 0', timeout=5000)
        advance(60000)
        assert find('#message').text_content() == 'Time to eat and drink!'
        assert clocks() == ['01:00', '02:00']
        advance(120000 * 90 + 5200)
        assert clocks() == ['00:55', '01:55']
        edit(1, 90)
        assert clocks() == ['00:55', '90:00']
        page.keyboard.press('Control+Alt+5')
        assert clocks() == ['05:00', '90:00']
        advance(300000)
        assert clocks() == ['01:00', '85:00']

        click('#reset')
        assert not find('#toast').is_visible() and clocks() == ['125:00', '45:00']
        click('article:first-child .switch')
        click('#test')
        assert find('#message').text_content() == 'Time to drink!'
        click('article:last-child .switch')
        assert find('#start').is_disabled()
        settings_click('#popup')
        assert checked('#chime') and not find('#toast').is_visible()
        settings_click('#chime')
        assert checked('#popup') and not checked('#chime')
        page.reload()
        assert not checked('#chime') and not checked('#motion')
        assert clocks() == ['OFF', 'OFF'] and find('#start').is_disabled()
        click('article:last-child .switch')
        assert clocks() == ['OFF', '45:00']

        settings_click('#motion')
        page.emulate_media(reduced_motion='reduce')
        page.wait_for_function('document.querySelector("#motion").disabled')
        assert not checked('#motion') and page.evaluate('document.getAnimations().length') == 0
        click('#test')
        assert find('#toast').is_visible()
        page.emulate_media(reduced_motion='no-preference')
        page.wait_for_function('!document.querySelector("#motion").disabled')
        assert checked('#motion') and page.evaluate('document.getAnimations().length') > 0
        click('#alerts')
        click('#test')
        assert page.evaluate('window.lastNotice') == ['Santos Vitals', 'Time to drink!']
        page.wait_for_function('document.querySelector("#toast").hidden', timeout=10000)

        click('article:first-child .switch')
        edit(0, 999)
        edit(1, 999)
        settings_click('#motion')
        for width in (320, 360, 385, 412, 555, 561, 580, 587, 631, 696, 706, 769, 925, 1920):
            page.set_viewport_size({'width': width, 'height': 820})
            assert page.evaluate("""() => {
                const controls = document.querySelectorAll('button,.interval,header,.step,.shortcuts,.pref,.options,.session,footer,.quick,.counts')
                return document.body.scrollWidth <= innerWidth &&
                  [...controls].every(el => el.scrollWidth <= el.offsetWidth + 1)
            }"""), width
        click('#settings')
        for width in (320, 360, 414, 540, 588, 744, 1200):
            page.set_viewport_size({'width': width, 'height': 820})
            for tab in ('profiles','sounds','display','keys'):
                click('[data-tab="'+tab+'"]')
                assert page.evaluate('''() => document.body.scrollWidth <= innerWidth &&
                  [...document.querySelectorAll('#panel *')].every(el => !el.offsetWidth ||
                    el.getBoundingClientRect().right <= innerWidth+1)'''), (width, tab)
        page.evaluate("""() => {
            localStorage.clear()
            localStorage.setItem('Food', '30')
            localStorage.setItem('Drink', '77')
        }""")
        page.reload()
        assert clocks() == ['120:00', '77:00']
        edit(0, 30)
        click(hunger + '.save')
        page.reload()
        assert clocks() == ['30:00', '77:00']
        click('#mini')
        hud = find('#hudView')
        def drag_hud(x, y, cancel=False):
            box = hud.bounding_box()
            page.mouse.move(box['x']+25, box['y']+18)
            page.mouse.down()
            page.mouse.move(x, y, steps=5)
            if cancel:
                page.keyboard.press('Escape')
            page.mouse.up()
            return hud.bounding_box()

        moved = drag_hud(180, 312)
        assert abs(moved['x']-155)<1 and abs(moved['y']-294)<1, moved
        page.reload()
        page.evaluate('document.fonts.ready')
        restored = hud.bounding_box()
        assert abs(restored['x']-155)<1 and abs(restored['y']-294)<1, restored
        assert drag_hud(1, 1, cancel=True)==restored
        edge = drag_hud(1199, 819)
        assert abs(edge['x']+edge['width']-1200)<1 and abs(edge['y']+edge['height']-820)<1
        click('#settings')
        click('[data-tab="display"]')
        assert find('#hudCorner').input_value()=='custom'
        find('#hudSize').select_option('150')
        find('#hudStyle').select_option('1')
        for width in (320, 720, 1650):
            page.set_viewport_size({'width':width, 'height':820})
            page.wait_for_function('''() => {
                const box = document.querySelector('#hudView').getBoundingClientRect()
                return Math.abs(box.right-innerWidth)<1 && Math.abs(box.bottom-innerHeight)<1
                       && box.left>=0 && box.top>=0 && document.body.scrollWidth<=innerWidth
            }''')
        find('#hudCorner').select_option('0')
        page.reload()
        assert hud.bounding_box()['x']==14 and hud.bounding_box()['y']==14
        assert not errors, errors
        browser.close()


if __name__ == '__main__':
    test_web()
    print('Browser timers, profiles, shortcuts, HUD, alert, animation and layout tests passed.')
