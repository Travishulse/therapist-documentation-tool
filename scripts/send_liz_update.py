import sys
import smtplib
from email.message import EmailMessage

sys.path.append(r'C:\Users\travi\.gemini\config\skills\phone-email\scripts')
from phone_email import get_credentials, SMTP_HOST, SMTP_SSL_PORT, SMTP_TLS_PORT

def send_update_to_liz(recipient="lwegner@campbelltherapyco.com", cc_travis=True):
    username, password = get_credentials()
    if not password:
        raise RuntimeError("No Yahoo credentials found in Credential Manager.")

    msg = EmailMessage()
    msg["From"] = username
    msg["To"] = recipient
    if cc_travis:
        msg["Cc"] = username
    msg["Subject"] = "Updated Therapist Documentation Tool — Web Link & Newest Release"

    body = """Hi Liz,

The newest version of the documentation tool is now live online! You can open and use it immediately in any browser on your computer or tablet without having to download or install anything:

👉 Live Web App:
https://travishulse.github.io/therapist-documentation-tool/

👉 Source & Releases (GitHub):
https://github.com/Travishulse/therapist-documentation-tool

What's New in This Update:
• Complete & Cleaned Clinical Library: Expanded to all 1,569 entries (1,385 interventions across 20 therapeutic modalities, 160 session themes, safety risk factors, and next-step plans) with full, clean sentence structures.
• Visual & Lighting Polish: Added soft directional lighting, subtle card depth reflections, and improved shadow contrast so options are even easier on the eyes during long charting blocks.
• Responsive Proportions & Zero Text Overflow: Refined card boundaries, badges, and layout ratios so text never trails off or crowds your screen.
• 100% Private & Client-Safe: Everything still runs completely locally inside your browser session, so no client notes or patient data ever leave your computer.
• One-Click EHR Copy: Just click any items to build your conjoined note, then tap 📋 Copy to paste straight into your EHR.

Take it for a spin on your next charting session and let me know how it feels!

Love,
Travis
"""

    msg.set_content(body)

    try:
        with smtplib.SMTP_SSL(SMTP_HOST, SMTP_SSL_PORT, timeout=20) as server:
            server.login(username, password)
            server.send_message(msg)
        print("Successfully sent update email to Liz Wegner via SSL 465.")
    except Exception as e:
        print(f"SSL failed ({e}), trying STARTTLS 587...")
        with smtplib.SMTP(SMTP_HOST, SMTP_TLS_PORT, timeout=20) as server:
            server.starttls()
            server.login(username, password)
            server.send_message(msg)
        print("Successfully sent update email to Liz Wegner via STARTTLS 587.")

if __name__ == "__main__":
    send_update_to_liz()

