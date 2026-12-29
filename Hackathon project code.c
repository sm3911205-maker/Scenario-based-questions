"""Lost & Found: describe any small clue, get the closest items.
Install: pip install streamlit sentence-transformers
Run:     streamlit run app.py
"""
import os
import sqlite3
import streamlit as st
from sentence_transformers import SentenceTransformer, util

DB = "lostfound.db"
PIN = os.getenv("STAFF_PIN", "1234")  # change before the demo


@st.cache_resource
def load_model():
    return SentenceTransformer("all-MiniLM-L6-v2")


def query(sql, args=()):
    con = sqlite3.connect(DB)
    with con:
        rows = con.execute(sql, args).fetchall()
    con.close()
    return rows


query("""CREATE TABLE IF NOT EXISTS items(
    id INTEGER PRIMARY KEY, description TEXT, place TEXT,
    found_on TEXT, secret TEXT, photo BLOB, returned INTEGER DEFAULT 0)""")
query("""CREATE TABLE IF NOT EXISTS claims(
    id INTEGER PRIMARY KEY, item_id INTEGER, name TEXT, contact TEXT, proof TEXT)""")


def search(clue, top=5):
    items = query("SELECT id, description, place, found_on, photo "
                  "FROM items WHERE returned = 0")
    if not items:
        return []
    model = load_model()
    texts = [f"{i[1]}. Found at {i[2]}" for i in items]
    scores = util.cos_sim(model.encode(clue), model.encode(texts))[0].tolist()
    ranked = sorted(zip(scores, items), key=lambda p: p[0], reverse=True)
    return ranked[:top]


st.title("🔎 Lost & Found")
find, add, staff = st.tabs(["I lost something", "I found something", "Staff"])

with find:
    clue = st.text_input("Type anything you remember",
                         placeholder="black bag with a cartoon keychain")
    if clue.strip():
        results = search(clue)
        if not results:
            st.info("No items have been reported yet.")
        for score, (item_id, desc, place, found_on, photo) in results:
            with st.container(border=True):
                st.subheader(desc)
                st.write(f"Found at {place} on {found_on}")
                st.caption(f"Similarity: {max(score, 0):.0%}")
                if photo:
                    st.image(photo, width=250)
                with st.expander("This is mine"):
                    with st.form(f"claim{item_id}", clear_on_submit=True):
                        name = st.text_input("Your name")
                        contact = st.text_input("Phone or email")
                        proof = st.text_area("Tell us a detail only the owner would know")
                        if st.form_submit_button("Send claim"):
                            if name and contact and proof:
                                query("INSERT INTO claims(item_id, name, contact, proof) "
                                      "VALUES(?,?,?,?)", (item_id, name, contact, proof))
                                st.success("Claim sent. Staff will verify it.")
                            else:
                                st.warning("Please fill in all three fields.")

with add:
    with st.form("add", clear_on_submit=True):
        desc = st.text_input("What is it? (colour, brand, type)")
        place = st.text_input("Where did you find it?")
        found_on = st.date_input("Date found")
        secret = st.text_input("Hidden detail (never shown to searchers)")
        photo = st.file_uploader("Photo (don't show the hidden detail)",
                                 type=["jpg", "jpeg", "png"])
        if st.form_submit_button("Add item"):
            if desc and place:
                query("INSERT INTO items(description, place, found_on, secret, photo) "
                      "VALUES(?,?,?,?,?)",
                      (desc, place, str(found_on), secret,
                       photo.getvalue() if photo else None))
                st.success("Item added.")
            else:
                st.warning("Description and place are required.")

with staff:
    if st.text_input("Staff PIN", type="password") == PIN:
        claims = query("""SELECT c.id, i.id, i.description, i.secret,
                          c.name, c.contact, c.proof
                          FROM claims c JOIN items i ON i.id = c.item_id
                          WHERE i.returned = 0""")
        if not claims:
            st.info("No pending claims.")
        for cid, item_id, desc, secret, name, contact, proof in claims:
            with st.container(border=True):
                st.text(f"Item: {desc}\nHidden detail: {secret or '(none)'}\n"
                        f"Claimant: {name}, {contact}\nTheir answer: {proof}")
                if st.button("Approve and mark returned", key=f"ok{cid}"):
                    query("UPDATE items SET returned = 1 WHERE id = ?", (item_id,))
                    st.rerun()
                if st.button("Reject", key=f"no{cid}"):
                    query("DELETE FROM claims WHERE id = ?", (cid,))
                    st.rerun()

