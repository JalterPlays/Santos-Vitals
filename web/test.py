"""Optional browser tests. Playwright serves the built HTML entirely in memory."""
import os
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
        page.goto('https://vitals.test/')
        page.evaluate('document.fonts.ready')
        find = page.locator

        def click(selector):
            find(selector).click()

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
        assert find('.item').evaluate_all('items => items.every(el => el.naturalWidth > 0)')
        assert find('#bell').evaluate('el => el.duration') == 1.8
        assert page.evaluate('document.getAnimations().length') > 0

        click('#motion')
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
        advance(23010)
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

        click('#reset')
        assert not find('#toast').is_visible() and clocks() == ['125:00', '45:00']
        click('article:first-child .switch')
        click('#test')
        assert find('#message').text_content() == 'Time to drink!'
        click('article:last-child .switch')
        assert find('#start').is_disabled()
        click('#popup')
        assert checked('#chime') and not find('#toast').is_visible()
        click('#chime')
        assert checked('#popup') and not checked('#chime')
        page.reload()
        assert not checked('#chime') and not checked('#motion')
        assert clocks() == ['OFF', 'OFF'] and find('#start').is_disabled()
        click('article:last-child .switch')
        assert clocks() == ['OFF', '45:00']

        click('#motion')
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
        click('#motion')
        for width in (320, 360, 385, 412, 555, 561, 580, 587, 631, 696, 706, 769, 925, 1920):
            page.set_viewport_size({'width': width, 'height': 820})
            assert page.evaluate("""() => {
                const controls = document.querySelectorAll('button,.interval,header,.step,.shortcuts,.pref,.options,.session,footer')
                return document.body.scrollWidth <= innerWidth &&
                  [...controls].every(el => el.scrollWidth <= el.offsetWidth + 1)
            }"""), width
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
        assert not errors, errors
        browser.close()


if __name__ == '__main__':
    test_web()
    print('Browser timer, alert, animation and layout tests passed.')
